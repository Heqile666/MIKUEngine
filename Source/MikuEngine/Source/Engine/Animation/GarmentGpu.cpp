#include "mikupch.h"
#include "GarmentGpu.h"
#include "GarmentTethers.h"
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <d3d11.h>
#include <d3dcompiler.h>
#include <wrl/client.h>
#include <array>
#include <cmath>
#include <cstring>
#include <stdexcept>

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "d3dcompiler.lib")
#pragma comment(lib, "dxgi.lib")

namespace MIKU
{
    namespace
    {
        using Microsoft::WRL::ComPtr;
        using Index = std::uint32_t;
        using Vec = glm::vec3;
        using Tri = glm::uvec3;
        constexpr Index ContinuousBody = 1u, SelfCollision = 2u;

        // The shader source travels with the executable. D3D11 runs on an
        // independent hardware compute context; no render-graph state is touched.
        constexpr char Source[] =
#include "GarmentGpuShaders.inl"
        ;
        enum Pass { Seed, Predict, BuildGrid, FindContacts, Forward, Backward, Commit, PassCount };
        constexpr const char* Names[] = {"Seed", "Predict", "BuildGrid", "FindContacts", "Forward", "Backward", "Commit"};

        void Require(bool ok, const char* msg)
        {
            if (!ok) { throw std::runtime_error(msg); }
        }

        void Check(HRESULT value, const char* what)
        {
            if (FAILED(value))
            {
                std::ostringstream s;
                s << "GPU cloth " << what << " (HRESULT 0x" << std::hex << static_cast<unsigned>(value) << ")";
                throw std::runtime_error(s.str());
            }
        }

        bool Finite(Vec p) { return std::isfinite(glm::dot(p,p)); }

        struct Node
        {
            Vec rest{};
            float mobility{};
            Index begin{}, split{}, end{}, panel{};
            float area{}, span = FLT_MAX, leash = FLT_MAX;
            Index pin = UINT32_MAX;
            float follow = 1.f, maxDistance = -1.f, thickness = -1.f;
            GarmentMesh::Backstop backstop;
        };
        struct Face
        {
            Tri ids;
            float area;
            Vec du{}, dv{};
        };
        struct Fold
        {
            glm::uvec4 ids;
            float angle, aspect;
        };
        struct Result { Vec x; Index flags; float change; };
        // b0 is 6.2 KiB, below the D3D11 64 KiB constant-buffer limit.
        // No extra UAVs or per-particle CPU work for driven contacts.
        constexpr Index MaxTouches = 64;
        struct TouchPose { glm::vec4 a, b, oldA, oldB, lo, hi; };
        struct alignas(16) Params
        {
            Index count, faceCount, clothFaces, hashMask;
            float h, decay, frequencySq, gain;
            float warp, weft, shear, bend;
            float density, thickness, friction, buckling;
            Vec gravity;
            float floorY;
            float travel, cellSize, stepFraction, drag;
            glm::vec4 rowX, rowY, rowZ;
            float maxPaintThickness;
            Index fitting, collisionFlags;
            float recovery;
            Vec air;
            float foldSupport;
            Index touchCount, padding[3];
            TouchPose touches[MaxTouches];
        };
        static_assert(sizeof(Node)==80 && sizeof(Face)==40 && sizeof(Fold)==24 &&
                      sizeof(TouchPose)==96 && sizeof(Params)==6336 && sizeof(Result)==20, "GPU cloth ABI");

        struct Topology
        {
            std::vector<Node> nodes;
            std::vector<Face> faces;
            std::vector<Fold> folds;
            std::vector<Index> ring;

            explicit Topology(const GarmentMesh& mesh)
            {
                const auto n = static_cast<Index>(mesh.rest.size());
                Require(n >= 3 && mesh.rest.size() < 1000000 && mesh.bodyRest.size() < 1000000 &&
                        !mesh.triangles.empty() && mesh.triangles.size() + mesh.bodyTriangles.size() < 2000000 &&
                        mesh.mobility.size() == n && mesh.panel.size() == n && (mesh.uv.empty() || mesh.uv.size() == n) &&
                        (mesh.follow.empty() || mesh.follow.size() == n),
                        "GPU cloth invalid mesh dimensions");
                Require(mesh.ValidPaint(), "GPU cloth invalid maxDistance or thickness paint");
                Require(mesh.backstops.empty() || mesh.backstops.size()==n,"Invalid cloth backstop count");
                nodes.resize(n + mesh.bodyRest.size());
                for (Index i=0; i<nodes.size(); ++i)
                {
                    Node& point = nodes[i];
                    point.rest = i<n ? mesh.rest[i] : mesh.bodyRest[i-n];
                    Require(Finite(point.rest),"GPU cloth invalid rest point");
                    if (i>=n) { continue; }
                    if (!mesh.backstops.empty())
                    {
                        point.backstop=mesh.backstops[i];
                        Require(point.backstop.extent>=0.f && std::isfinite(point.backstop.extent) &&
                                (!point.backstop.extent || (point.backstop.face<mesh.bodyTriangles.size() &&
                                 Finite(point.backstop.bary))),"Invalid cloth backstop");
                    }
                    point.panel = mesh.panel[i];
                    point.mobility = mesh.mobility[i];
                    Require(point.mobility >= 0.f && point.mobility <= 1.f,"GPU cloth invalid mobility");
                    if (!mesh.maxDistance.empty()) { point.maxDistance = mesh.maxDistance[i]; }
                    if (!mesh.thickness.empty()) { point.thickness = mesh.thickness[i]; }
                    if (point.maxDistance == 0.f) { point.mobility = 0.f; }
                    if (!mesh.follow.empty()) { point.follow = mesh.follow[i]; }
                    Require(point.follow >= 0.f && std::isfinite(point.follow*point.follow),
                            "GPU cloth invalid follow multiplier");
                }
                struct Shared { Index opposite; float area; };
                std::unordered_map<std::uint64_t,Shared> edges;
                std::vector<std::vector<Index>> incident(n), bends(n);
                for (Tri t : mesh.triangles)
                {
                    Require((std::max)({t.x,t.y,t.z})<n, "GPU cloth invalid face");
                    const Vec e = nodes[t.y].rest-nodes[t.x].rest, f = nodes[t.z].rest-nodes[t.x].rest;
                    const auto raw = glm::cross(e,f);
                    const float twice = glm::length(raw);
                    if (twice < 1.e-10f) { continue; }
                    const Vec normal = raw/twice;
                    Vec warp = e;
                    if (!mesh.uv.empty())
                    {
                        const auto a = mesh.uv[t.y]-mesh.uv[t.x];
                        const auto b = mesh.uv[t.z]-mesh.uv[t.x];
                        Require(std::isfinite(glm::dot(a,a)+glm::dot(b,b)), "GPU cloth invalid UVs");
                        const auto v = a.x*f-b.x*e;
                        if (glm::dot(v,v) > 1.e-20f) { warp = v; }
                    }
                    warp = glm::normalize(warp);
                    // UV sets the grain only. Measure free lengths on the actual
                    // garment so an atlas scale or mirror cannot prestrain it.
                    const Vec weft = glm::cross(warp,normal);
                    const auto coefficients = [&](Vec direction)
                    {
                        const float y = glm::dot(glm::cross(direction,f),normal)/twice;
                        const float z = glm::dot(glm::cross(e,direction),normal)/twice;
                        return Vec(-y-z,y,z);
                    };
                    const float area = .5f*twice;
                    const Index j = static_cast<Index>(faces.size());
                    faces.push_back({t,area,coefficients(weft),coefficients(warp)});
                    for (Index k=0; k<3; ++k)
                    {
                        const Index a=t[k], b=t[(k+1)%3], c=t[(k+2)%3];
                        nodes[a].area += area/3;
                        incident[a].push_back(j*4+k);
                        const Vec edge = nodes[b].rest-nodes[a].rest;
                        const float length = glm::length(edge);
                        nodes[a].span = (std::min)(nodes[a].span,length);
                        nodes[b].span = (std::min)(nodes[b].span,length);
                        const auto key = std::uint64_t((std::min)(a,b)) << 32 | (std::max)(a,b);
                        auto entry = edges.emplace(key,Shared{c,area});
                        if (entry.second) { continue; }
                        const Index d = entry.first->second.opposite;
                        if (d == c) { continue; }
                        const Vec other = glm::cross(nodes[d].rest-nodes[a].rest,edge);
                        const float rest = std::atan2(glm::dot(edge/length,glm::cross(raw,other)),glm::dot(raw,other));
                        const float aspect = length*length/(entry.first->second.area+area);
                        const glm::uvec4 ids(a,b,c,d);
                        const Index idx = static_cast<Index>(folds.size());
                        folds.push_back({ids,rest,glm::clamp(aspect,.04f,12.f)});
                        for (Index l=0;l<4;++l) { bends[ids[l]].push_back(idx*4+l); }
                    }
                }
                Require(!faces.empty(),"GPU cloth has no usable triangles");

                // Geodesic upper bound to the nearest fixed point. It only
                // becomes active if local iterations have not transmitted a
                // tension wave along a long strip quickly enough.
                std::vector<float> mobility(n);
                for (Index i=0; i<n; ++i)
                {
                    Node& a = nodes[i];
                    if (a.area < 1.e-12f) { a.mobility = 0.f; a.span = .001f; }
                    mobility[i]=a.mobility;
                    a.begin = static_cast<Index>(ring.size());
                    ring.insert(ring.end(),incident[i].begin(),incident[i].end());
                    a.split = static_cast<Index>(ring.size());
                    ring.insert(ring.end(),bends[i].begin(),bends[i].end());
                    a.end = static_cast<Index>(ring.size());
                }
                const auto tethers=GarmentTethers(mesh,mobility);
                for (Index i=0; i<n; ++i)
                {
                    nodes[i].pin=tethers[i].pin;
                    // An edge walk overestimates the unfolded length on
                    // diagonal paths. Tighten it only for near-flat sheets,
                    // retaining the full allowance around bends and slits.
                    const auto& link=tethers[i];
                    const float straight=link.chord/(std::max)(1.e-7f,link.length);
                    nodes[i].leash=1.035f*glm::mix(link.length,link.chord,glm::smoothstep(.78f,.96f,straight));
                }
                for (Tri t : mesh.bodyTriangles)
                {
                    Require((std::max)({t.x,t.y,t.z}) < mesh.bodyRest.size(),"GPU cloth invalid collision face");
                    faces.push_back({t+n,0.f});
                }
            }
        };
        using Compiled = std::array<ComPtr<ID3DBlob>,PassCount>;
        Compiled CompileShaders()
        {
            Compiled blobs;
            for (Index i=0; i<PassCount; ++i)
            {
                ComPtr<ID3DBlob> diagnostic;
                const HRESULT hr = D3DCompile(Source,sizeof(Source)-1,"GarmentGpuShaders.inl",nullptr,nullptr,
                                              Names[i],"cs_5_0",D3DCOMPILE_OPTIMIZATION_LEVEL3,0,
                                              &blobs[i],&diagnostic);
                if (FAILED(hr) && diagnostic)
                { throw std::runtime_error(static_cast<const char*>(diagnostic->GetBufferPointer())); }
                Check(hr,"shader compilation");
            }
            return blobs;
        }
    }

    struct GarmentGpu::Data
    {
        ComPtr<ID3D11Device> device;
        ComPtr<ID3D11DeviceContext> context;
        ComPtr<ID3D11ComputeShader> kernels[PassCount];
        ComPtr<ID3D11Buffer> constants, readback, input, body;
        ComPtr<ID3D11ShaderResourceView> srvs[6];
        ComPtr<ID3D11UnorderedAccessView> uavs[7];
        ComPtr<ID3D11Buffer> resultBuffer;
        Params params{};
        std::vector<Vec> upload;
        std::vector<Vec> previousBody;
        std::vector<GarmentFrame::Touch> previousTouches;
        std::vector<Vec> restCloth, restBody;
        bool seeded = false;

        void CreateDevice()
        {
            ComPtr<IDXGIFactory1> factory;
            Check(CreateDXGIFactory1(IID_PPV_ARGS(&factory)),"adapter enumeration");
            ComPtr<IDXGIAdapter1> selected;
            SIZE_T mostMemory = 0;
            for (Index i=0; ; ++i)
            {
                ComPtr<IDXGIAdapter1> adapter;
                const HRESULT h = factory->EnumAdapters1(i,&adapter);
                if (h == DXGI_ERROR_NOT_FOUND) { break; }
                Check(h,"enumerating DXGI adapters");
                DXGI_ADAPTER_DESC1 desc{};
                if (FAILED(adapter->GetDesc1(&desc)) || (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)) { continue; }
                if (selected && desc.DedicatedVideoMemory<=mostMemory) { continue; }
                selected = adapter;
                mostMemory = desc.DedicatedVideoMemory;
            }
            Require(bool(selected),"No hardware adapter for GPU cloth");
            const D3D_FEATURE_LEVEL level = D3D_FEATURE_LEVEL_11_0;
            Check(D3D11CreateDevice(selected.Get(),D3D_DRIVER_TYPE_UNKNOWN,nullptr,0,&level,1,
                                    D3D11_SDK_VERSION,&device,nullptr,&context),"D3D11 compute device");
            static const Compiled compiled = CompileShaders();
            for (Index i=0; i<PassCount; ++i)
            {
                Check(device->CreateComputeShader(compiled[i]->GetBufferPointer(),compiled[i]->GetBufferSize(),
                                                  nullptr,&kernels[i]),"creating kernel");
            }
        }

        ComPtr<ID3D11Buffer> Allocate(Index stride, size_t count, Index bind, const void* data=nullptr)
        {
            const auto bytes = stride*(std::max)(size_t(1),count);
            Require(bytes <= UINT32_MAX, "GPU cloth buffer too big");
            D3D11_BUFFER_DESC d{};
            d.ByteWidth = static_cast<UINT>(bytes);
            d.BindFlags = bind;
            if (!bind) { d.Usage = D3D11_USAGE_STAGING; d.CPUAccessFlags = D3D11_CPU_ACCESS_READ; }
            if (bind & (D3D11_BIND_UNORDERED_ACCESS | D3D11_BIND_SHADER_RESOURCE))
            {
                d.MiscFlags = D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;
                d.StructureByteStride = stride;
            }
            D3D11_SUBRESOURCE_DATA initial{data};
            ComPtr<ID3D11Buffer> buffer;
            Check(device->CreateBuffer(&d,data && count ? &initial : nullptr,&buffer),"allocating buffer");
            return buffer;
        }

        template<class T>
        ComPtr<ID3D11Buffer> ReadOnly(Index i, const std::vector<T>& values)
        {
            auto buffer = Allocate(sizeof(T),values.size(),D3D11_BIND_SHADER_RESOURCE,values.data());
            Check(device->CreateShaderResourceView(buffer.Get(),nullptr,&srvs[i]),"creating SRV");
            return buffer;
        }

        ComPtr<ID3D11Buffer> Writable(Index i, Index stride, Index count)
        {
            auto buffer = Allocate(stride,count,D3D11_BIND_UNORDERED_ACCESS);
            Check(device->CreateUnorderedAccessView(buffer.Get(),nullptr,&uavs[i]),"creating UAV");
            return buffer;
        }

        explicit Data(const GarmentMesh& mesh)
        {
            Topology t(mesh);
            CreateDevice();
            params.count = static_cast<Index>(mesh.rest.size());
            params.faceCount = static_cast<Index>(t.faces.size());
            params.clothFaces = params.faceCount-static_cast<Index>(mesh.bodyTriangles.size());
            for (float t : mesh.thickness) { params.maxPaintThickness = (std::max)(params.maxPaintThickness, t); }
            Index buckets = 1024;
            while (buckets < params.faceCount*12) { buckets*=2; }
            params.hashMask = buckets-1;
            upload.resize(t.nodes.size());
            previousBody = mesh.bodyRest;
            restBody = mesh.bodyRest;
            restCloth = mesh.rest;
            ReadOnly(0,t.nodes); ReadOnly(1,t.faces); ReadOnly(2,t.folds); ReadOnly(3,t.ring);
            input = ReadOnly(4,upload);
            body = ReadOnly(5,previousBody);
            constants = Allocate(sizeof(Params),1,D3D11_BIND_CONSTANT_BUFFER);
            Writable(0,6*sizeof(Vec),params.count); // History, including last converged normal
            Writable(1,sizeof(Vec),params.count);
            Writable(2,sizeof(Vec),params.count);
            Writable(3,29*sizeof(float),params.count); // Body, two cloth layers, capsule and friction
            Writable(4,sizeof(Index),buckets);
            Writable(5,sizeof(Index),params.faceCount*8);
            resultBuffer = Writable(6,sizeof(Result),params.count);
            readback = Allocate(sizeof(Result),params.count,0);

            ID3D11ShaderResourceView* read[6];
            ID3D11UnorderedAccessView* write[7];
            for (Index i=0;i<6;++i) { read[i]=srvs[i].Get(); }
            for (Index i=0;i<7;++i) { write[i]=uavs[i].Get(); }
            context->CSSetConstantBuffers(0,1,constants.GetAddressOf());
            context->CSSetShaderResources(0,6,read);
            context->CSSetUnorderedAccessViews(0,7,write,nullptr);
        }

        ~Data()
        {
            if (context)
            {
                context->ClearState();
                context->Flush();
            }
        }

        void Run(Pass pass)
        {
            const Index jobs = pass == BuildGrid ? params.faceCount : params.count;
            context->CSSetShader(kernels[pass].Get(),nullptr,0);
            context->Dispatch((jobs+127)/128,1,1);
        }

        void RefreshContacts()
        {
            const UINT clear[] = {UINT32_MAX,UINT32_MAX,UINT32_MAX,UINT32_MAX};
            context->ClearUnorderedAccessViewUint(uavs[4].Get(),clear);
            Run(BuildGrid);
            Run(FindContacts);
        }

        void Step(const GarmentFrame& frame, std::vector<Vec>& solved, GarmentStats& stats, bool fitting = false,
                  bool readResult = true)
        {
            const auto& m = frame.material;
            const float dt = frame.dt;
            Require(frame.targets.size() == params.count && frame.body.size() == previousBody.size() &&
                    dt>=0 && dt<=.1f && m.density>0 && m.thickness>0 && m.limit>=0 &&
                    m.warp>=0 && m.weft>=0 && m.shear>=0 && m.bending>=0 &&
                    m.damping>=0 && m.friction>=0 && m.buckling>=0 && m.buckling<=1 &&
                    Finite(frame.gravity) && Finite(frame.airVelocity) && m.frequency>=0 && frame.collision.Valid() &&
                    m.motionAir>=0 && m.motionAir<=2 && m.foldSupport>=0 && m.foldSupport<=1 &&
                    std::isfinite(m.density+m.thickness+m.limit+m.warp+m.weft+m.shear+m.bending+
                                  m.damping+m.friction+std::abs(m.floor)+m.frequency*m.frequency+std::abs(m.gain)),
                    "Invalid GPU cloth frame");
            for (int i=0;i<4;++i)
            {
                const auto column = frame.previousToCurrent[i];
                Require(std::isfinite(glm::dot(column,column)), "Invalid GPU cloth transform");
            }
            std::copy(frame.targets.begin(),frame.targets.end(),upload.begin());
            std::copy(frame.body.begin(),frame.body.end(),upload.begin()+params.count);
            Require(std::all_of(upload.begin(),upload.end(),Finite),"Invalid GPU cloth pose");

            params.fitting=fitting;
            params.collisionFlags=(frame.collision.continuous ? ContinuousBody : 0u) |
                                  (frame.collision.selfCollision ? SelfCollision : 0u);
            params.recovery=frame.collision.recovery;
            params.air=fitting ? Vec(0) : frame.airVelocity*m.motionAir;
            params.foldSupport=m.foldSupport;
            params.h=dt; params.decay=std::exp(-m.damping*dt);
            params.frequencySq = 39.478418f*m.frequency*m.frequency;
            params.gain=m.gain;
            params.warp=m.warp; params.weft=m.weft; params.shear=m.shear; params.bend=m.bending;
            params.density=m.density; params.thickness=m.thickness; params.friction=m.friction;
            params.buckling=m.buckling; params.gravity=frame.gravity; params.floorY=m.floor;
            params.travel=m.limit; params.cellSize=.035f; params.stepFraction=.49f; params.drag=.42f;
            Require(frame.touches.size()<=MaxTouches, "GPU cloth supports at most 64 touch capsules");
            params.touchCount=static_cast<Index>(frame.touches.size());
            const bool sweep=seeded && dt>0.f && frame.collision.continuous &&
                             previousTouches.size()==frame.touches.size();
            for (Index i=0; i<params.touchCount; ++i)
            {
                const auto& t=frame.touches[i];
                Require(Finite(t.a) && Finite(t.b) && t.radius>0.f && t.friction>=0.f &&
                        std::isfinite(t.radius+t.friction), "Invalid GPU cloth touch");
                const auto& old=previousTouches.size()==frame.touches.size() ? previousTouches[i] : t;
                const bool history=seeded && dt>0.f && previousTouches.size()==frame.touches.size();
                const Vec a=history ? Vec(frame.previousToCurrent*glm::vec4(old.a,1.f)) : t.a;
                const Vec b=history ? Vec(frame.previousToCurrent*glm::vec4(old.b,1.f)) : t.b;
                const Vec pad(t.radius+(std::max)(params.maxPaintThickness,m.thickness)+.00025f);
                Vec lo=glm::min(t.a,t.b), hi=glm::max(t.a,t.b);
                if (sweep) { lo=glm::min(lo,glm::min(a,b)); hi=glm::max(hi,glm::max(a,b)); }
                params.touches[i]={{t.a,t.radius},{t.b,t.friction},{a,0.f},{b,0.f},{lo-pad,0.f},{hi+pad,0.f}};
            }
            previousTouches=frame.touches;
            const auto transform = glm::transpose(frame.previousToCurrent);
            params.rowX=transform[0]; params.rowY=transform[1]; params.rowZ=transform[2];
            context->UpdateSubresource(constants.Get(),0,nullptr,&params,0,0);
            context->UpdateSubresource(input.Get(),0,nullptr,upload.data(),0,0);
            if (!previousBody.empty())
            { context->UpdateSubresource(body.Get(),0,nullptr,previousBody.data(),0,0); }
            previousBody=frame.body;
            stats = {};
            if (!seeded || dt==0)
            {
                Run(Seed);
                seeded=true;
                solved=frame.targets;
                return;
            }
            Run(Predict);
            // One iteration is a pair of Jacobi sweeps, returning the
            // updated state to p. Rebuild contact planes every four pairs.
            for (Index i=0; i<frame.collision.iterations; ++i)
            {
                if (i%4==0 || (params.touchCount && i+1==frame.collision.iterations)) { RefreshContacts(); }
                Run(Forward);
                Run(Backward);
            }
            Run(Commit);
            // Predict reads history written by Commit on this same context.
            // Only a consumed pose needs a staging copy and a blocking Map.
            if (!readResult) { return; }
            context->CopyResource(readback.Get(),resultBuffer.Get());

            solved.resize(params.count);
            D3D11_MAPPED_SUBRESOURCE mapped{};
            Check(context->Map(readback.Get(),0,D3D11_MAP_READ,0,&mapped),"reading simulation");
            const auto* result = static_cast<const Result*>(mapped.pData);
            bool ok = true;
            for (Index i=0; i<params.count; ++i)
            {
                const auto& v = result[i];
                solved[i]=v.x;
                ok &= Finite(v.x) && std::isfinite(v.change);
                stats.bodyContacts += v.flags&1;
                stats.selfContacts += (v.flags>>1)&1;
                stats.residual = (std::max)(stats.residual,v.change);
            }
            context->Unmap(readback.Get(),0);
            Require(ok,"GPU cloth returned non-finite data");
            stats.iterations=2*frame.collision.iterations;
        }
    };

    GarmentGpu::GarmentGpu() = default;
    GarmentGpu::~GarmentGpu() = default;
    GarmentGpu::GarmentGpu(GarmentGpu&&) noexcept = default;
    GarmentGpu& GarmentGpu::operator=(GarmentGpu&&) noexcept = default;

    bool GarmentGpu::Bind(const GarmentMesh& mesh, std::string& error)
    {
        data.reset();
        error.clear();
        try { data=std::make_unique<Data>(mesh); return true; }
        catch (const std::exception& e) { error=e.what(); return false; }
    }

    bool GarmentGpu::Step(const GarmentFrame& frame, std::vector<Vec>& solved,
                          GarmentStats& stats, std::string& error, bool readFit, Output output)
    {
        error.clear();
        stats={};
        try
        {
            Require(bool(data),"GPU cloth has not been bound");
            if (frame.dt==0 && frame.body.size()==data->restBody.size() &&
                frame.targets.size()==data->restCloth.size() && !frame.body.empty())
            {
                // A clip may start with a limb already through a panel. Sweep
                // from the reference fit to the first pose, without storing
                // any of that artificial motion as a playback velocity.
                float reach=0.f;
                for (size_t i=0; i<frame.body.size(); ++i)
                { reach=(std::max)(reach,glm::distance(frame.body[i],data->restBody[i])); }
                if (reach>.012f && std::isfinite(reach))
                {
                    GarmentFrame pose=frame;
                    pose.targets=data->restCloth;
                    pose.body=data->restBody;
                    pose.previousToCurrent=glm::mat4(1.f);
                    data->Step(pose,solved,stats);
                    pose.dt=1.f/120.f;
                    const int steps=int((std::min)(24.f,std::ceil(reach/.025f)));
                    for (int j=1;j<=steps;++j)
                    {
                        const float t=float(j)/float(steps);
                        for (size_t i=0; i<pose.body.size(); ++i)
                        { pose.body[i]=glm::mix(data->restBody[i],frame.body[i],t); }
                        for (size_t i=0; i<pose.targets.size(); ++i)
                        { pose.targets[i]=glm::mix(data->restCloth[i],frame.targets[i],t); }
                        data->Step(pose,solved,stats,true,readFit && j==steps);
                    }
                    if (!readFit) { solved=frame.targets; }
                    return true;
                }
            }
            data->Step(frame,solved,stats,false,output==Output::Publish);
            return true;
        }
        catch (const std::exception& e)
        {
            error=e.what();
            data.reset();
            solved.clear();
            stats={};
            return false;
        }
    }
}
