#include "mikupch.h"
#include "GarmentPlayer.h"
#include "GarmentAir.h"
#include "ClothProperties.h"
#include "ContactTransform.h"
#include "GarmentMesh.h"
#include "GarmentGpu.h"
#include "GarmentOffline.h"
#include "Engine/AssetManagement/MeshAsset.h"
#include "Foundation/Hash/Sha256.h"
#include "GarmentCache.h"
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstring>
#include <limits>
#include <future>

namespace MIKU
{
    namespace
    {
        using Vec = glm::vec3;
        using Clock = std::chrono::steady_clock;
        using Adjustments = std::map<std::string, Vec>;
        using Index = std::uint32_t;
        constexpr Index SamplesPerSecond = 60;
        constexpr Index Substeps = 2;
        // One position delta takes six bytes. No pointer casts on unaligned data.
        struct Packed { std::int16_t x, y, z; };
        static_assert(sizeof(Packed) == 6);
        Vec Decode(const char* bytes)
        {
            Packed p{};
            std::memcpy(&p, bytes, sizeof(p));
            return Vec(p.x, p.y, p.z) / 65536.f;
        }
        bool Encode(char* bytes, const Vec& offset)
        {
            if (!(glm::dot(offset, offset) <= .49f * .49f)) { return false; }
            const auto q = [](float x) { return static_cast<std::int16_t>(std::round(x * 65536.f)); };
            const Packed p{q(offset.x), q(offset.y), q(offset.z)};
            std::memcpy(bytes, &p, sizeof(p));
            return true;
        }

        struct MotionInput
        {
            std::shared_ptr<const GarmentBinding> binding;
            std::shared_ptr<const CompiledAnimation> clip;
            ClothProperties material;
            ClothCollisionSettings collision;
            GarmentAir air;
            MeshSkinning skin; // only FK/IK and reference arrays for a background bake
            Adjustments adjustments;
            std::vector<Index> replaced;
            bool loop = false;
            Index intervals = 0;
            size_t Stride() const { return binding->Mesh().rest.size() * sizeof(Packed); }
            GarmentCache::Layout Layout() const { return {intervals + 1, Stride()}; }

            std::string Key() const
            {
                // The same compiled pose, skin mapping and material can share the result
                // across scenes. Local mesh space deliberately excludes actor placement.
                if (!clip || clip->PoseKey().empty()) { return {}; }
                std::string bytes;
                const auto append = [&](const auto& value) {
                    bytes.append(reinterpret_cast<const char*>(&value), sizeof(value));
                };
                append(binding->Signature());
                append(intervals); append(Substeps); append(loop); append(material.gravityScale);
                // Contact inspection and render-only margins never affect
                // the cached particle trajectory.
                append(collision.target); append(collision.continuous); append(collision.selfCollision);
                append(collision.iterations); append(collision.recovery);
                const auto& m = material;
                for (float v : {m.density,m.warp,m.weft,m.shear,m.bending,m.buckling,m.damping,m.thickness,
                                m.friction,m.frequency,m.gain,m.limit,m.floor,m.motionAir,m.foldSupport}) { append(v); }
                if (m.motionAir>0.f) { air.AppendBindingKey(append); }
                const auto& skeleton = skin.skeleton;
                for (const auto& b : skeleton.bones)
                {
                    append(b.parent);
                    append(b.localBind); append(b.inverseBind);
                }
                append(std::uint64_t(skeleton.singleLinkIK.size()));
                for (const auto& ik : skeleton.singleLinkIK)
                { append(ik.joint); append(ik.effector); append(ik.target); }
                append(std::uint64_t(replaced.size()));
                for (auto i : replaced) { append(i); }
                for (const auto& [name, v] : adjustments)
                {
                    append(std::uint64_t(name.size())); bytes += name;
                    append(v.x); append(v.y); append(v.z);
                }
                return Sha256({"MIKU.garment.5", clip->PoseKey(), bytes});
            }
        };

        struct BakeOutput
        {
            std::unique_ptr<GarmentCache::Writer> writer;
            std::string error;
            GarmentStats peak;
            double stepMs = 0.;
        };

        struct Progress
        {
            std::atomic<bool> cancel{false};
            std::atomic<Index> completed{0};
        };

        BakeOutput Bake(const MotionInput& input, Progress& progress, const std::filesystem::path& path,
                        const std::string& key)
        {
            BakeOutput result;
            GarmentOffline solver;
            const auto& mesh = input.binding->Mesh();
            if (!solver.Bind(mesh, result.error)) { return result; }
            result.writer = std::make_unique<GarmentCache::Writer>();
            if (!result.writer->Open(path, key, input.Layout(), result.error)) { return result; }
            std::string packedFrame(input.Stride(), '\0');
            AnimationSampler sampler;
            std::vector<BonePose> bonePose;
            std::vector<glm::mat4> globals;
            GarmentFrame frame;
            frame.material = input.material;
            frame.collision = input.collision;
            frame.gravity *= input.material.gravityScale;
            auto air = input.air;
            std::vector<Vec> solved, first;
            const float dt = input.clip->Duration() / float(input.intervals * Substeps);
            const auto start = Clock::now();
            Index extra = 0;
            // At a continuous loop simulate a short overlap into the next cycle.
            // Cross-fade offsets (not trajectories) to avoid a snap to the bind shape.
            for (Index s = 0; s <= (input.intervals + extra) * Substeps; ++s)
            {
                if (progress.cancel.load()) { return {}; }
                const Index tick = s <= input.intervals * Substeps ? s : s - input.intervals * Substeps;
                const float time = tick == input.intervals * Substeps ? input.clip->Duration() : float(tick) * dt;
                if (!sampler.Sample(*input.clip, time, bonePose)) { result.error = "Cannot sample the animation"; break; }
                for (auto j : input.replaced) { bonePose[j] = {}; }
                auto local = input.skin.ComposePose(bonePose, input.adjustments, input.clip->HasBakedConstraints());
                input.skin.ComputeGlobals(local, globals);
                input.binding->Sample(globals, frame);
                if (s == 0 && input.loop) { first = frame.targets; }
                frame.dt = s == 0 ? 0.f : dt;
                frame.airVelocity = air.Sample(globals, frame.previousToCurrent, frame.dt);
                GarmentStats stats;
                if (!solver.Step(frame, solved, stats, result.error) || solved.size() != mesh.rest.size())
                {
                    if (result.error.empty()) { result.error = "Offline solver returned incomplete positions"; }
                    break;
                }
                result.peak.bodyContacts = (std::max)(result.peak.bodyContacts, stats.bodyContacts);
                result.peak.selfContacts = (std::max)(result.peak.selfContacts, stats.selfContacts);
                result.peak.iterations = (std::max)(result.peak.iterations, stats.iterations);
                result.peak.residual = (std::max)(result.peak.residual, stats.residual);
                if (s % Substeps != 0) { continue; }
                const Index index = s / Substeps;
                const bool overlap = index > input.intervals;
                const Index output = overlap ? index - input.intervals : index;
                if (overlap && !result.writer->Read(output, packedFrame, result.error)) { return result; }
                auto* dest = packedFrame.data();
                const float blend = overlap ? glm::smoothstep(0.f, float(extra), float(output)) : 0.f;
                float gap = 0.f;
                for (size_t i = 0; i < solved.size(); ++i)
                {
                    const auto offset = solved[i] - frame.targets[i];
                    char* packed = dest + i * sizeof(Packed);
                    if (index == input.intervals && input.loop)
                    { gap = (std::max)(gap, glm::distance(first[i], frame.targets[i])); }
                    if (!Encode(packed, overlap ? glm::mix(offset, Decode(packed), blend) : offset))
                    { result.error = "Invalid offline displacement"; return result; }
                }
                if (!result.writer->Write(output, packedFrame, result.error)) { return result; }
                if (index == input.intervals && input.loop && gap < .01f && input.intervals >= 8)
                {
                    extra = (std::min)(Index(14), input.intervals / 3);
                    if (!result.writer->Write(0, packedFrame, result.error)) { return result; }
                }
                progress.completed.store((std::min)(index, input.intervals));
            }
            if (!result.error.empty() || !result.writer->Finish(result.error)) { return result; }
            result.stepMs = std::chrono::duration<double, std::milli>(Clock::now() - start).count() /
                            ((input.intervals + extra) * Substeps);
            return result;
        }
    }

    struct GarmentPlayer::Data
    {
        MotionInput input;
        GarmentStatus status;
        std::unique_ptr<GarmentGpu> gpu;
        bool failed = false;
        GarmentFrame frame;
        float skirtWeight = 1.f, trainWeight = 1.f;
        glm::mat4 previous{1.f};
        std::vector<Vec> positions, offsets;
        std::string key;
        GarmentCache::Reader cache;
        // Adjacent indices occupy opposite slots, including when playing backwards.
        struct Slot { Index index = UINT32_MAX; std::string bytes; };
        Slot slots[2];
        std::uint64_t revision = 0;
        float last = std::numeric_limits<float>::quiet_NaN();
        Progress progress;
        std::future<BakeOutput> worker;
        ~Data()
        {
            progress.cancel.store(true);
            if (worker.valid()) { worker.wait(); }
        }

        const char* Frame(Index index)
        {
            auto& slot = slots[index % 2];
            if (slot.index != index)
            {
                slot.index = UINT32_MAX;
                if (!cache.Read(index, slot.bytes, status.message))
                {
                    status.ready = false;
                    status.peakMm = 0.f;
                    last = std::numeric_limits<float>::quiet_NaN();
                    return nullptr;
                }
                slot.index = index;
            }
            return slot.bytes.data();
        }
        void Read()
        {
            static std::atomic<std::uint64_t> generation{0};
            status.ready = false;
            status.peakMm = 0.f;
            last = std::numeric_limits<float>::quiet_NaN();
            for (auto& slot : slots) { slot.index = UINT32_MAX; }
            if (!cache.Open(status.cache, key, input.Layout(), status.message) || !Frame(0)) { return; }
            revision = ++generation;
            status.message = "Baked cache ready";
            status.completed = status.frames;
            status.ready = true;
        }
        void Poll()
        {
            if (!worker.valid()) { return; }
            status.completed = progress.completed.load();
            if (worker.wait_for(std::chrono::seconds(0)) != std::future_status::ready) { return; }
            status.baking = false;
            try
            {
                auto result = worker.get();
                if (progress.cancel.load()) { status.message = "Bake cancelled"; return; }
                if (!result.error.empty()) { status.message = result.error; return; }
                if (!result.writer || !result.writer->Commit(status.message)) { return; }
                status.stats = result.peak;
                status.stepMs = result.stepMs;
                Read();
            }
            catch (const std::exception& e) { status.message = e.what(); }
        }
    };

    GarmentPlayer::GarmentPlayer() = default;
    GarmentPlayer::~GarmentPlayer() = default;

    void GarmentPlayer::Bind(std::shared_ptr<const GarmentBinding> binding, const MeshAsset& mesh,
                             const SecondaryMotionSettings& settings, const ClothProperties& material,
                             std::shared_ptr<const CompiledAnimation> clip,
                             const Adjustments& adjustments, const std::vector<Index>& replaced,
                             const std::filesystem::path& cacheRoot, bool loop)
    {
        data = std::make_unique<Data>();
        auto& d = *data;
        auto& input = d.input;
        if (settings.garmentDrive == GarmentDrive::Groups)
        {
            d.skirtWeight = settings.skirt.weight;
            d.trainWeight = settings.train.weight;
        }
        input.binding = std::move(binding);
        const auto& domain = input.binding->Mesh();
        d.status.vertices = Index(domain.rest.size());
        d.status.triangles = Index(domain.triangles.size());
        d.status.bodyTriangles = Index(domain.bodyTriangles.size());
        d.offsets.resize(domain.rest.size());
        input.material = material;
        input.collision = settings.collision;
        if (material.motionAir>0.f) { input.air.Bind(*mesh.skin); }
        if (settings.garment == GarmentMode::Realtime)
        {
            d.frame.material = input.material;
            d.frame.collision = input.collision;
            d.status.message = "GPU VBD awaiting a live pose";
            return;
        }
        // The swept contact solver can follow a sliding panel farther around a
        // bent leg before the travel safeguard is needed.
        input.material.limit = material.bakedLimit;
        if (!clip || !(clip->Duration() > 0.f)) { d.status.message = "Choose an animation to bake"; return; }
        if (cacheRoot.empty()) { d.status.message = "A project cache directory is required"; return; }
        const double intervals = (std::max)(1., std::ceil(double(clip->Duration()) * SamplesPerSecond - .0001));
        // Include up to 14 loop samples in the 32-bit substep counter.
        if (!std::isfinite(intervals) || intervals > (UINT32_MAX - 1) / Substeps - 14)
        { d.status.message = "Animation exceeds the cloth step counter"; return; }
        input.intervals = Index(intervals);
        if (!input.Layout().Valid()) { d.status.message = "Invalid cloth cache dimensions"; return; }
        input.clip = std::move(clip);
        input.loop = loop;
        input.adjustments = adjustments;
        input.replaced = replaced;
        input.skin.skeleton = mesh.skin->skeleton;
        input.skin.evaluationOrder = mesh.skin->evaluationOrder;
        input.skin.referenceGlobals = mesh.skin->referenceGlobals;
        d.key = input.Key();
        if (d.key.empty()) { d.status.message = "Cannot identify animation"; return; }
        d.status.cache = cacheRoot / (d.key + ".mcloth");
        d.status.frames = input.intervals + 1;
        d.Read();
    }

    void GarmentPlayer::Step(const std::vector<glm::mat4>& globals, const glm::mat4& transform, float dt,
                             bool publish, const std::vector<MotionTouch>& touches)
    {
        if (!data) { return; }
        auto& d = *data;
        if (d.failed) { return; }
        std::string error;
        const auto fail = [&] {
            d.status.message = error.empty() ? "Invalid GPU result" : error;
            d.status.ready = false;
            d.failed = true;
            d.gpu.reset();
            MIKU_CORE_WARN("Realtime cloth: {}", d.status.message);
        };
        if (!d.gpu)
        {
            d.gpu = std::make_unique<GarmentGpu>();
            if (!d.gpu->Bind(d.input.binding->Mesh(), error)) { fail(); return; }
            dt = 0.f;
        }
        const auto begin = Clock::now();
        d.input.binding->Sample(globals, d.frame);
        d.frame.touches.clear();
        for (const auto& touch : touches)
        {
            const auto& shape = touch.shape;
            if (shape.a >= globals.size() || shape.b >= globals.size())
            { error = "Invalid garment touch bone"; fail(); return; }
            const auto& a=globals[shape.a];
            const auto& b=globals[shape.b];
            const float radius=shape.radius*ContactScale(a,b);
            if (radius==0.f) { continue; }
            d.frame.touches.push_back({
                Vec(a * glm::vec4(shape.offsetA, 1.f)),
                Vec(b * glm::vec4(shape.offsetB, 1.f)),
                radius, touch.friction});
        }
        d.frame.dt = dt;
        const auto inverse = glm::inverse(transform);
        d.frame.previousToCurrent = dt > 0.f ? inverse * d.previous : glm::mat4(1.f);
        d.frame.airVelocity = d.input.air.Sample(globals, d.frame.previousToCurrent, dt);
        d.frame.gravity = glm::mat3(inverse) * Vec(0.f, -9.81f * d.input.material.gravityScale, 0.f);
        d.previous = transform;
        // Always publish a seed, including a discontinuous loop with no following step.
        const auto output = publish || dt == 0.f ? GarmentGpu::Output::Publish : GarmentGpu::Output::Defer;
        if (!d.gpu->Step(d.frame, d.positions, d.status.stats, error, d.status.ready, output))
        { fail(); return; }
        if (output == GarmentGpu::Output::Defer)
        {
            // If sampling the next pose fails, do not expose stale offsets to
            // Apply or mask the animation with the preceding tick's garment.
            d.status.ready = false;
            d.status.peakMm = 0.f;
            d.status.stepMs = 0.;
            return;
        }
        if (d.positions.size() != d.offsets.size() || d.frame.targets.size() != d.offsets.size())
        { fail(); return; }
        float peak = 0.f;
        for (size_t i = 0; i < d.positions.size(); ++i)
        {
            auto v = d.positions[i] - d.frame.targets[i];
            const float distance = glm::length(v);
            if (!(distance < .5f)) { fail(); return; }
            d.offsets[i] = v;
            peak = (std::max)(peak, distance);
        }
        d.status.peakMm = peak * 1000.f;
        d.status.ready = true;
        d.status.message = "GPU VBD active";
        d.status.stepMs = std::chrono::duration<double, std::milli>(Clock::now() - begin).count();
    }

    void GarmentPlayer::Apply(SkeletalMeshPose& pose, std::vector<Index>& changed, float weight) const
    {
        if (data && data->status.ready && weight > 0.f)
        { data->input.binding->Apply(pose, data->offsets, changed, weight, data->skirtWeight, data->trainWeight); }
    }

    bool GarmentPlayer::Ready() const { return data && data->status.ready; }

    void GarmentPlayer::Poll()
    {
        if (data) { data->Poll(); }
    }

    GarmentStatus GarmentPlayer::Status()
    {
        if (!data) { return {}; }
        data->Poll();
        return data->status;
    }

    bool GarmentPlayer::Start(std::string& error)
    {
        if (!data || data->status.cache.empty())
        { error = data ? data->status.message : "No garment binding"; return false; }
        auto& d = *data;
        d.Poll();
        if (d.status.baking) { error = "Already baking this garment"; return false; }
        d.progress.cancel.store(false);
        d.progress.completed.store(0);
        try
        {
            d.worker = std::async(std::launch::async, [&d] { return Bake(d.input, d.progress, d.status.cache, d.key); });
            d.status.baking = true;
            d.status.completed = 0;
            d.status.message = "Baking offline cloth";
            return true;
        }
        catch (const std::exception& e) { error = d.status.message = e.what(); return false; }
    }

    void GarmentPlayer::Cancel()
    {
        if (data && data->status.baking) { data->progress.cancel.store(true); }
    }

    std::uint64_t GarmentPlayer::SampleCache(float seconds)
    {
        if (!data) { return 0; }
        auto& d = *data;
        d.Poll();
        if (!d.status.ready || !d.input.clip || !std::isfinite(seconds)) { return 0; }
        if (seconds == d.last) { return d.revision; }
        const auto& input = d.input;
        const double frame = std::clamp(double(seconds) / input.clip->Duration(), 0., 1.) * input.intervals;
        const auto a = Index(frame), b = (std::min)(a + 1, input.intervals);
        const auto* p = d.Frame(a);
        if (!p) { return 0; }
        const auto* q = frame == a ? p : d.Frame(b);
        if (!q) { return 0; }
        d.last = seconds;
        float peak = 0.f;
        for (auto& v : d.offsets)
        {
            v = glm::mix(Decode(p), Decode(q), float(frame - a));
            peak = (std::max)(peak, glm::dot(v, v));
            p += sizeof(Packed); q += sizeof(Packed);
        }
        d.status.peakMm = std::sqrt(peak) * 1000.f;
        return d.revision;
    }
}
