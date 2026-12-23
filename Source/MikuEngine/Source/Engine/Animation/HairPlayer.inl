// Implementation included by World/SecondaryMotion.cpp. Each world binding owns
// its histories. Workers only see immutable rig and clip snapshots.
#include "HairPlayer.h"
#include "GarmentAir.h"
#include "HairXpbd.h"
#include "HairRods.h"
#include "Foundation/Hash/Sha256.h"
#include "Foundation/IO/TextFile.h"
#include <atomic>
#include <chrono>
#include <cstring>
#include <fstream>
#include <future>
#include <stdexcept>

namespace MIKU
{
    struct HairPlayer::Data
    {
        using Index = std::uint32_t;
        using V = glm::vec3;
        using Q = glm::quat;
        static constexpr unsigned Samples = 60, Steps = 4;
        static constexpr size_t Digest = 64;
        static_assert(sizeof(Q) == 4 * sizeof(float));
        HairSettings settings;
        HairStatus status;
        GarmentAir air;
        HairXpbd realtime;
        HairRods articulated;
        bool useFrames=false;
        glm::mat4 previous{1.f};
        // Only FK, IK and bind data are needed by a bake. Do not retain any
        // references to scene objects, rendering buffers or the world.
        MeshSkinning skeleton;
        MeshSkinning guides;
        std::vector<glm::mat4> extended;
        void Extend(std::vector<glm::mat4>& globals) const
        {
            for (auto i=globals.size();i<guides.skeleton.bones.size();++i)
            {
                const auto& b=guides.skeleton.bones[i];
                const glm::mat4 child=globals[b.parent]*b.localBind;
                globals.push_back(child);
            }
        }
        MotionRig rig;
        std::shared_ptr<const CompiledAnimation> clip;
        std::map<std::string,V> edits;
        std::vector<Index> joints, replaced;
        bool loop = false;
        Index intervals = 0;
        std::string key;
        std::vector<Q> rotations, sampled;
        float last = -1.f;
        std::uint64_t revision = 0;
        std::atomic<bool> cancel{false};
        std::atomic<Index> progress{0};
        std::future<std::vector<Q>> job;
        ~Data()
        {
            cancel.store(true);
            if (job.valid()) { job.wait(); }
        }

        std::string Key() const
        {
            std::string bytes;
            const auto put = [&](const auto& v) { bytes.append(reinterpret_cast<const char*>(&v),sizeof(v)); };
            const auto text = [&](const std::string& s) { put(std::uint64_t(s.size())); bytes+=s; };
            put(loop); put(intervals); put(Steps);
            put(settings.gravityScale); put(settings.motionAir); put(settings.drag);
            put(settings.twist); put(settings.selfCollision);
            put(settings.cohesion); put(settings.shapeMemory); put(settings.friction); put(settings.responseTime);
            if (settings.motionAir>0.f) { air.AppendBindingKey(put); }
            const auto& sk = guides.skeleton;
            put(std::uint64_t(sk.bones.size()));
            for (const auto& b : sk.bones)
            { text(b.name); put(b.parent); put(b.localBind); put(b.inverseBind); }
            put(std::uint64_t(sk.singleLinkIK.size()));
            for (const auto& ik : sk.singleLinkIK) { put(ik.joint); put(ik.effector); put(ik.target); }
            put(std::uint64_t(replaced.size()));
            for (auto j : replaced) { put(j); }
            put(std::uint64_t(edits.size()));
            for (const auto& [name, v] : edits) { text(name); put(v); }
            put(std::uint64_t(rig.chains.size()));
            for (const auto& c : rig.chains)
            {
                put(c.mask); put(std::uint64_t(c.joints.size()));
                for (auto j : c.joints) { put(j); }
                const auto& t = c.tuning;
                put(t.mode); put(t.weight); put(t.frequency); put(t.damping); put(t.gain); put(t.limits);
                put(std::uint64_t(c.segments.size()));
                for (const auto& s : c.segments) { put(s.mobility); put(s.bending); put(s.inertia); put(s.radius); }
            }
            put(std::uint64_t(rig.colliders.size()));
            for (const auto& c : rig.colliders)
            { put(c.a); put(c.b); put(c.offsetA); put(c.offsetB); put(c.radius); put(c.mask); }
            return Sha256({"MIKU.hair.rods.7",clip->PoseKey(),bytes});
        }

        size_t Count() const { return (size_t(intervals)+1)*joints.size(); }
        static std::string_view Bytes(const std::vector<Q>& v)
        { return {reinterpret_cast<const char*>(v.data()),v.size()*sizeof(Q)}; }

        std::vector<Q> Load() const
        {
            std::ifstream file(status.cache, std::ios::binary | std::ios::ate);
            if (!file || file.tellg()!=std::streamoff(Digest+Count()*sizeof(Q))) { return {}; }
            std::string checksum(Digest,'\0');
            std::vector<Q> values(Count());
            file.seekg(0);
            if (!file.read(checksum.data(),Digest) ||
                !file.read(reinterpret_cast<char*>(values.data()),Count()*sizeof(Q)) ||
                Sha256({key,Bytes(values)})!=checksum) { return {}; }
            for (const auto& q : values)
            { if (!(std::abs(glm::dot(q,q)-1.f)<.001f)) { return {}; } }
            return values;
        }

        std::vector<Q> Bake()
        {
            HairRods rods;
            AnimationSampler sampler;
            std::vector<BonePose> pose, offsets;
            std::vector<glm::mat4> globals;
            std::vector<Q> out(Count());
            auto flow=air;
            const glm::mat4 identity(1.f);
            const float duration=clip->Duration();
            const Index ticks=intervals*Steps;
            const float dt=duration/ticks;
            const auto evaluate=[&](Index tick) {
                const float time=tick==ticks ? duration : tick*dt;
                if (!sampler.Sample(*clip,time,pose)) { throw std::runtime_error("Cannot sample hair animation."); }
                for (auto j : replaced) { pose[j]={}; }
                auto local=skeleton.ComposePose(pose,edits,clip->HasBakedConstraints());
                skeleton.ComputeGlobals(local,globals);
                Extend(globals);
            };
            // Warm up continuous cycles from the end, not from a duplicate of
            // the first frame. Preserve authored cuts on discontinuous loops.
            bool periodic=loop;
            if (periodic)
            {
                evaluate(ticks);
                const auto end=globals;
                evaluate(0);
                for (const auto& chain : rig.chains)
                {
                    for (auto j : {chain.joints.front(),chain.joints.back()})
                    { if (glm::distance(V(globals[j][3]),V(end[j][3]))>.02f) { periodic=false; } }
                }
            }
            const Index warmup=periodic ? Samples*Steps : 0;
            for (Index s=0; s<=ticks+warmup; ++s)
            {
                if (cancel.load()) { return {}; }
                const Index tick=s<warmup ? (ticks-(warmup-s)%ticks)%ticks : s-warmup;
                evaluate(tick);
                const float h=s==0 ? 0.f : dt;
                offsets.assign(globals.size(),BonePose{});
                const auto wind=flow.Sample(globals,identity,h)*settings.motionAir;
                rods.Step(rig,guides,globals,identity,h,wind,settings,UINT32_MAX,offsets,nullptr);
                if (s<warmup || tick%Steps) { continue; }
                const auto frame=tick/Steps;
                for (size_t j=0; j<joints.size(); ++j)
                {
                    const auto q=offsets[joints[j]].rotation;
                    if (!(std::abs(glm::dot(q,q)-1.f)<.001f)) { throw std::runtime_error("Invalid hair rotation."); }
                    out[frame*joints.size()+j]=glm::normalize(q);
                }
                progress.store(frame+1);
            }
            if (periodic)
            {
                // Blend just the small remaining mismatch in local rotations.
                const auto overlap=(std::min)(intervals, Samples/8);
                const size_t end=size_t(intervals)*joints.size();
                for (size_t j=0; j<joints.size(); ++j)
                {
                    const Q delta=glm::inverse(out[j])*out[end+j];
                    for (Index frame=0; frame<overlap; ++frame)
                    {
                        auto& q=out[frame*joints.size()+j];
                        q=glm::normalize(q*glm::slerp(Q(1,0,0,0),delta,1.f-glm::smoothstep(0.f,float(overlap),float(frame))));
                    }
                }
            }
            if (cancel.load()) { return {}; }
            std::string bytes=Sha256({key,Bytes(out)});
            if (bytes.size()!=Digest) { throw std::runtime_error("Cannot verify hair cache."); }
            bytes.append(Bytes(out));
            std::filesystem::create_directories(status.cache.parent_path());
            std::string error;
            if (!WriteTextFileAtomically(status.cache,bytes,&error)) { throw std::runtime_error(error); }
            return out;
        }

        void Activate(std::vector<Q> values)
        {
            static std::atomic<std::uint64_t> serial{0};
            rotations=std::move(values);
            revision=++serial;
            status.ready=true;
            status.completed=status.frames;
            status.message="Baked rods ready";
        }
    };

    HairPlayer::HairPlayer() = default;
    HairPlayer::~HairPlayer() = default;

    void HairPlayer::Bind(const MotionRig& rig, const MeshSkinning& skin, const HairSettings& settings,
                          std::shared_ptr<const CompiledAnimation> clip, const std::map<std::string,glm::vec3>& edits,
                          const std::vector<std::uint32_t>& replaced, const std::filesystem::path& root, bool loop)
    {
        data=std::make_unique<Data>();
        auto& d=*data;
        d.settings=settings;
        d.status.chains=static_cast<unsigned>(rig.chains.size());
        if (rig.chains.empty()) { d.status.message="No active guides. Check Hair drive and the preset."; return; }
        d.guides.skeleton=skin.skeleton;
        d.guides.referenceGlobals=skin.referenceGlobals;
        d.rig.chains=rig.chains;
        d.rig.colliders=rig.colliders;
        d.rig.colliders.insert(d.rig.colliders.end(),rig.hairColliders.begin(),rig.hairColliders.end());
        for (auto& c : d.rig.chains)
        {
            d.status.joints+=static_cast<unsigned>(c.joints.size());
            d.joints.insert(d.joints.end(),c.joints.begin(),c.joints.begin()+c.Driven());
            if (!c.joints.empty() && c.HasVirtualTip())
            {
                // A virtual endpoint exists only in the solver. The actual
                // skeleton, clip binding, offsets and cached rotations stay real.
                MeshBone tip;
                tip.parent=static_cast<int>(c.joints.back());
                tip.localBind[3]=glm::vec4(c.virtualTip,1.f);
                const auto ref=d.guides.referenceGlobals[tip.parent]*tip.localBind;
                tip.inverseBind=glm::inverse(ref);
                c.joints.push_back(static_cast<unsigned>(d.guides.skeleton.bones.size()));
                d.guides.skeleton.bones.push_back(tip);
                d.guides.referenceGlobals.push_back(ref);
            }
        }
        if (clip)
        {
            for (auto j : clip->TargetBoneIndices())
            { if (std::find(replaced.begin(),replaced.end(),j)!=replaced.end()) { ++d.status.replacedTracks; } }
        }
        if (d.joints.empty()) { d.status.message="No active guides. Check Hair drive and the preset."; return; }
        if (settings.motionAir>0.f) { d.air.Bind(skin); }
        if (IsLiveHair(settings.solver))
        {
            d.status.ready=true;
            d.status.message=settings.solver==HairSolver::Pmx ? "PMX rigid bodies (Bullet)" :
                             settings.solver==HairSolver::Hybrid ? "Hybrid guides and sliding sheets" : "Realtime XPBD";
            return;
        }
        if (!clip || !(clip->Duration()>0.f) || clip->PoseKey().empty())
        { d.status.message="Select an animation clip to bake."; return; }
        if (root.empty()) { d.status.message="Set a project cache directory."; return; }
        const auto intervals=(std::max)(1.,std::ceil(double(clip->Duration())*Data::Samples-.0001));
        if ((intervals+1)*d.joints.size()*sizeof(glm::quat)>256.*1024*1024)
        { d.status.message="Hair cache exceeds 256 MiB. Use a shorter clip."; return; }
        d.intervals=static_cast<unsigned>(intervals);
        d.status.frames=d.intervals+1;
        d.skeleton.skeleton=skin.skeleton;
        d.skeleton.evaluationOrder=skin.evaluationOrder;
        d.skeleton.referenceGlobals=skin.referenceGlobals;
        d.clip=std::move(clip);
        d.loop=loop;
        d.edits=edits;
        d.replaced=replaced;
        d.key=d.Key();
        if (d.key.size()!=Data::Digest) { d.status.message="Cannot identify hair clip."; return; }
        d.status.cache=root/(d.key+".mhair");
        try
        {
            auto cached=d.Load();
            if (!cached.empty()) { d.Activate(std::move(cached)); return; }
            d.job=std::async(std::launch::async,[&d] { return d.Bake(); });
            d.status.baking=true;
            d.status.message="Baking Cosserat rods";
        }
        catch (const std::exception& e) { d.status.message=e.what(); }
    }

    void HairPlayer::Step(const MotionRig& rig, const MeshSkinning& skin, const std::vector<glm::mat4>& globals,
                          const glm::mat4& world, float dt, unsigned limit, std::vector<BonePose>& offsets,
                          SecondaryMotionDebug* debug, HairObstacles* objects, float begin, float end,
                          float sampleDt)
    {
        if (!data || !data->status.ready || !IsLiveHair(data->settings.solver)) { return; }
        auto& d=*data;
        // Attachment offsets can move independently of the leader's pose.
        // Keep the extended guide topology and existing velocities intact.
        if (d.rig.colliders.size()==rig.colliders.size()+rig.hairColliders.size())
        { std::copy(rig.hairColliders.begin(),rig.hairColliders.end(),d.rig.colliders.begin()+rig.colliders.size()); }
        const auto frame=dt>0.f ? glm::inverse(world)*d.previous : glm::mat4(1.f);
        const float airDt=dt>0.f && sampleDt>0.f ? sampleDt : dt;
        const glm::vec3 airWorld=glm::mat3(world)*d.air.Sample(globals,frame,airDt)*d.settings.motionAir;
        const size_t real=offsets.size();
        offsets.resize(d.guides.skeleton.bones.size());
        // At full detail keep a material frame on each link. Its bending
        // constraint can transfer torque back up the chain as well as down.
        // The reduced guide set only needs the positional XPBD path.
        const bool frames=d.settings.solver!=HairSolver::Realtime || limit>=d.rig.chains.size();
        const float h=frames==d.useFrames ? dt : 0.f;
        d.useFrames=frames;
        auto controls=d.settings;
        if (controls.solver==HairSolver::Realtime) { controls.twist=1.f-controls.twist; }
        // Split the high-detail 120 Hz tick. Interpolate BOTH moving frames
        // and capsule targets so the second half does not see a sudden stop.
        // The previous extended pose is scratch after the midpoint solve.
        if (frames && h>0.f && d.extended.size()==offsets.size())
        {
            d.extended.resize(globals.size());
            for (size_t i=0;i<globals.size();++i)
            { d.extended[i]=(d.extended[i]+globals[i])*.5f; }
            d.Extend(d.extended);
            const float mid=.5f*(begin+end);
            if (objects) { objects->Interval(begin,mid); }
            d.articulated.Step(d.rig,d.guides,d.extended,(world+d.previous)*.5f,
                               .5f*h,airWorld,controls,limit,offsets,nullptr,objects);
            begin=mid;
        }
        d.previous=world;
        d.extended=globals;
        d.Extend(d.extended);
        if (objects) { objects->Interval(begin,end); }
        if (frames) { d.articulated.Step(d.rig,d.guides,d.extended,world,.5f*h,airWorld,controls,limit,offsets,debug,objects); }
        else { d.realtime.Step(d.rig,d.guides,d.extended,world,h,airWorld,d.settings,limit,offsets,debug,objects); }
        offsets.resize(real);
    }

    void HairPlayer::Poll()
    {
        if (!data || !data->job.valid()) { return; }
        auto& d=*data;
        d.status.completed=d.progress.load();
        if (d.job.wait_for(std::chrono::seconds(0))!=std::future_status::ready) { return; }
        d.status.baking=false;
        try
        {
            auto out=d.job.get();
            if (out.size()!=d.Count()) { d.status.message="Incomplete hair bake."; return; }
            d.Activate(std::move(out));
        }
        catch (const std::exception& e) { d.status.message=e.what(); }
    }

    HairStatus HairPlayer::Status()
    {
        Poll();
        return data ? data->status : HairStatus{};
    }

    std::uint64_t HairPlayer::Sample(float seconds)
    {
        Poll();
        if (!data || !data->revision || !std::isfinite(seconds)) { return 0; }
        auto& d=*data;
        if (d.last==seconds && !d.sampled.empty()) { return d.revision; }
        const double at=std::clamp(double(seconds)/d.clip->Duration(),0.,1.)*d.intervals;
        const auto a=static_cast<unsigned>(at), b=(std::min)(a+1,d.intervals);
        d.sampled.resize(d.joints.size());
        for (size_t j=0; j<d.joints.size(); ++j)
        {
            const auto start=d.rotations[a*d.joints.size()+j], end=d.rotations[b*d.joints.size()+j];
            d.sampled[j]=glm::normalize(glm::slerp(start,end,float(at-a)));
        }
        d.last=seconds;
        return d.revision;
    }

    void HairPlayer::Apply(std::vector<BonePose>& local) const
    {
        if (!data || data->sampled.empty()) { return; }
        for (size_t j=0; j<data->joints.size(); ++j)
        {
            auto& q=local[data->joints[j]].rotation;
            q=glm::normalize(q*data->sampled[j]);
        }
    }
}
