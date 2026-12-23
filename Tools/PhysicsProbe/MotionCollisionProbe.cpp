// Jolt.h must precede all other Jolt headers.
#include <Jolt/Jolt.h>
#include <Jolt/RegisterTypes.h>
#include <Jolt/Core/Factory.h>
#include <Jolt/Physics/PhysicsSystem.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/Physics/Collision/CollideShape.h>
#include <Jolt/Physics/Collision/Shape/CapsuleShape.h>
#include <Jolt/Physics/Collision/Shape/SphereShape.h>
#include <glm/glm.hpp>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace
{
    using namespace JPH;
    using Clock = std::chrono::steady_clock;
    using Mask = std::uint64_t;
    struct Point { glm::vec3 center; float radius; };
    struct Capsule { glm::vec3 a, b; float radius; };
    struct Snapshot
    {
        std::vector<Point> points;
        std::vector<Capsule> capsules;
    };

    Snapshot ReadSnapshot(const std::filesystem::path& path)
    {
        std::ifstream stream(path);
        if (!stream) { throw std::runtime_error("Cannot open contacts file"); }
        Snapshot data;
        std::string line;
        size_t number = 0;
        while (std::getline(stream, line))
        {
            ++number;
            std::istringstream fields(line);
            char kind;
            if (!(fields >> kind) || kind == '#') { continue; }
            float x, y, z, u, v, w, r;
            std::string extra;
            const auto invalid = [&]() { return std::runtime_error("Invalid record at line " + std::to_string(number)); };
            if (!(fields >> x >> y >> z)) { throw invalid(); }
            if (kind == 'c' && !(fields >> u >> v >> w)) { throw invalid(); }
            if (!(fields >> r) || !(r > 0.f) || (fields >> extra)) { throw invalid(); }
            if (kind == 'p') { data.points.push_back({{x, y, z}, r}); }
            else if (kind == 'c') { data.capsules.push_back({{x, y, z}, {u, v, w}, r}); }
            else { throw invalid(); }
        }
        if (stream.bad() || data.points.empty() || data.capsules.empty() || data.capsules.size() > 64)
        { throw std::runtime_error("Expected sphere samples and 1 to 64 capsules"); }
        return data;
    }

    struct JoltRuntime
    {
        JoltRuntime()
        {
            RegisterDefaultAllocator();
            Factory::sInstance = new Factory();
            RegisterTypes();
        }
        ~JoltRuntime()
        {
            UnregisterTypes();
            delete Factory::sInstance;
            Factory::sInstance = nullptr;
        }
    };

    struct Layer final : BroadPhaseLayerInterface
    {
        uint GetNumBroadPhaseLayers() const override { return 1; }
        BroadPhaseLayer GetBroadPhaseLayer(ObjectLayer) const override { return BroadPhaseLayer(0); }
#if defined(JPH_EXTERNAL_PROFILE) || defined(JPH_PROFILE_ENABLED)
        const char* GetBroadPhaseLayerName(BroadPhaseLayer) const override { return "Character"; }
#endif
    };

    // Same GLM projection and strict overlap as SkirtMotion.cpp. Both paths receive
    // world-space inputs prepared in advance.
    Mask Analytic(const Point& p, const std::vector<Capsule>& capsules)
    {
        Mask result = 0;
        for (size_t i = 0; i < capsules.size(); ++i)
        {
            const auto& c = capsules[i];
            const glm::vec3 axis = c.b - c.a;
            const float n = glm::dot(axis, axis);
            const glm::vec3 closest = n < 1.e-12f ? c.a :
                c.a + axis * glm::clamp(glm::dot(axis, p.center - c.a) / n, 0.f, 1.f);
            const glm::vec3 delta = p.center - closest;
            const float radius = p.radius + c.radius;
            if (glm::dot(delta, delta) < radius * radius) { result |= Mask(1) << i; }
        }
        return result;
    }

    struct Hits final : CollideShapeCollector
    {
        Mask mask = 0;
        void AddHit(const CollideShapeResult& hit) override
        {
            if (hit.mPenetrationDepth > 0.f) { mask |= Mask(1) << hit.mBodyID2.GetIndex(); }
        }
    };

    Vec3 ToJolt(glm::vec3 v) { return Vec3(v.x, v.y, v.z); }

    struct Scene
    {
        Layer layer;
        ObjectVsBroadPhaseLayerFilter layerFilter;
        ObjectLayerPairFilter pairs;
        PhysicsSystem world;
        CollideShapeSettings settings;
        std::vector<RefConst<Shape>> spheres;
        std::vector<BodyID> bodies;

        explicit Scene(const Snapshot& data)
        {
            world.Init(64, 1, 64, 64, layer, layerFilter, pairs);
            settings.mCollisionTolerance = 1.e-6f;
            for (const auto& point : data.points) { spheres.emplace_back(new SphereShape(point.radius)); }
            auto& api = world.GetBodyInterface();
            for (const auto& c : data.capsules)
            {
                const Vec3 axis = ToJolt(c.b - c.a);
                const bool sphere = axis.LengthSq() < 1.e-12f;
                RefConst<Shape> shape;
                if (sphere) { shape = new SphereShape(c.radius); }
                else { shape = new CapsuleShape(.5f * axis.Length(), c.radius); }
                const auto rotation = sphere ? Quat::sIdentity() : Quat::sFromTo(Vec3::sAxisY(), axis.Normalized());
                const auto center = ToJolt(sphere ? c.a : (c.a + c.b) * .5f);
                BodyCreationSettings body(shape.GetPtr(), center, rotation, EMotionType::Static, 0);
                // Fixed IDs let us compare the full set of point/capsule pairs, not just hit totals.
                const BodyID id(static_cast<uint32>(bodies.size()), 1);
                if (!api.CreateBodyWithID(id, body)) { throw std::runtime_error("Failed to create capsule"); }
                api.AddBody(id, EActivation::DontActivate);
                bodies.push_back(id);
            }
            world.OptimizeBroadPhase();
        }

        ~Scene()
        {
            for (const auto& id : bodies)
            {
                world.GetBodyInterface().RemoveBody(id);
                world.GetBodyInterface().DestroyBody(id);
            }
        }

        Mask Query(size_t i, Vec3 center) const
        {
            Hits hits;
            world.GetNarrowPhaseQuery().CollideShape(spheres[i].GetPtr(), Vec3::sReplicate(1.f),
                RMat44::sTranslation(center), settings, RVec3::sZero(), hits);
            return hits.mask;
        }
    };

    constexpr size_t BatchSize = 64;
    constexpr size_t Samples = 101;
    volatile Mask checksum = 0;

    template<class Query>
    double Measure(size_t pointCount, const Query& query)
    {
        const auto start = Clock::now();
        for (size_t pass = 0; pass < BatchSize; ++pass)
        {
            Mask hash = 0;
            for (size_t i = 0; i < pointCount; ++i) { hash = hash * 31 + query(i); }
            checksum += hash;
        }
        return std::chrono::duration<double, std::micro>(Clock::now() - start).count() / BatchSize;
    }

    size_t Probe(Snapshot data, float shift)
    {
        for (auto& capsule : data.capsules)
        {
            capsule.a.x -= shift;
            capsule.b.x -= shift;
        }
        const auto start = Clock::now();
        const Scene scene(data);
        const double setup = std::chrono::duration<double, std::micro>(Clock::now() - start).count();
        const auto native = [&](size_t i) { return Analytic(data.points[i], data.capsules); };
        const auto jolt = [&](size_t i) { return scene.Query(i, ToJolt(data.points[i].center)); };
        const size_t count = data.points.size();
        size_t nPairs = 0, jPairs = 0, mismatches = 0, touched = 0;
        for (size_t i = 0; i < count; ++i)
        {
            const auto a = native(i), b = jolt(i);
            touched += a != 0;
            for (size_t k = 0; k < data.capsules.size(); ++k)
            {
                const Mask bit = Mask(1) << k;
                nPairs += (a & bit) != 0;
                jPairs += (b & bit) != 0;
                if ((a ^ b) & bit)
                {
                    ++mismatches;
                    std::cerr << "Mismatch at point " << i << ", capsule " << k << ", left shift " << shift << "\n";
                }
            }
        }
        Measure(count, native);
        Measure(count, jolt);
        std::array<double, Samples> timesA{}, timesB{};
        for (size_t i = 0; i < Samples; ++i)
        {
            if (i % 2 == 0) { timesA[i] = Measure(count, native); }
            timesB[i] = Measure(count, jolt);
            if (i % 2 == 1) { timesA[i] = Measure(count, native); }
        }
        std::sort(timesA.begin(), timesA.end());
        std::sort(timesB.begin(), timesB.end());
        std::cout << shift << ',' << nPairs << ',' << jPairs << ',' << mismatches << ',' << touched << ','
                  << timesA[50] << ',' << timesA[95] << ',' << timesB[50] << ',' << timesB[95] << ',' << setup << '\n';
        if (mismatches) { throw std::runtime_error("Contact pair sets differ"); }
        return nPairs;
    }
}

#ifdef _WIN32
int wmain(int argc, wchar_t** argv)
#else
int main(int argc, char** argv)
#endif
{
    try
    {
        if (argc != 2) { throw std::runtime_error("Usage: MotionCollisionProbe <MotionStudy.contacts>"); }
        const Snapshot data = ReadSnapshot(argv[1]);
        const JoltRuntime runtime;
        std::cout << std::fixed << std::setprecision(3)
                  << "points=" << data.points.size() << " capsules=" << data.capsules.size()
                  << " samples=" << Samples << " passes_per_sample=" << BatchSize << "\n"
                  << "B_left_m,analytic_pairs,jolt_pairs,mismatches,points_hit,analytic_p50_us,analytic_p95_us,"
                     "jolt_p50_us,jolt_p95_us,jolt_scene_setup_us\n";
        const auto separated = Probe(data, 0.f);
        const auto near = Probe(data, .67f);
        const auto close = Probe(data, .75f);
        if (separated || !(near || close)) { throw std::runtime_error("Expected separate and overlapping cases"); }
        return 0;
    }
    catch (const std::exception& e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
