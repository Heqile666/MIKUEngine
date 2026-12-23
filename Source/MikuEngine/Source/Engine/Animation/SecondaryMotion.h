#pragma once
#include "ClothCollision.h"
#include "PhysicsPaint.h"
#include <glm/glm.hpp>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace MIKU
{
    enum class MotionMode { Auto, Animation, Blend, Replace };
    enum class MotionQuality { Auto, Near, Medium, Far };
    enum class MotionSolver { Legacy, XPBD, VBD };
    enum class HairSolver { Legacy, Realtime, Baked, Pmx, Hybrid };
    inline constexpr const char* HairSolverNames[] = {"Legacy", "Realtime", "Baked", "Pmx", "Hybrid"};
    inline bool IsLiveHair(HairSolver solver)
    {
        return solver == HairSolver::Realtime || solver == HairSolver::Pmx || solver == HairSolver::Hybrid;
    }
    enum class GarmentMode { Proxy, Realtime, Baked };
    enum class GarmentDrive { Groups, Replace };
    enum class GarmentFabric { Satin, Chiffon, Denim };
    inline constexpr const char* GarmentModeNames[] = {"Proxy", "Realtime", "Baked"};
    inline constexpr const char* GarmentDriveNames[] = {"Groups", "Replace"};
    inline constexpr const char* GarmentFabricNames[] = {"Satin", "Chiffon", "Denim"};
    inline constexpr const char* MotionSolverNames[] = {"Legacy", "XPBD", "VBD"};
    inline constexpr const char* MotionQualityNames[] = {"Auto", "Near", "Medium", "Far"};
    inline constexpr const char* MotionModeNames[] = {"Auto", "Animation", "Blend", "Replace"};
    inline bool ParseMotionMode(const std::string& name, MotionMode& result)
    {
        for (unsigned i = 0; i < sizeof(MotionModeNames) / sizeof(MotionModeNames[0]); ++i)
        {
            if (name == MotionModeNames[i]) { result = static_cast<MotionMode>(i); return true; }
        }
        return false;
    }

    struct MotionTuning
    {
        bool enabled = true;
        MotionMode mode = MotionMode::Auto;
        float weight = 1.f, frequency = 4.5f, damping = .65f, gain = .35f;
        // Springs: ellipsoid radii. Hair/skirt: cone (radians), radius. Train: displacement,
        // contact thickness and inward limit. All lengths are in metres.
        glm::vec3 limits{.010f, .005f, .006f};

        bool operator==(const MotionTuning& b) const
        {
            return enabled == b.enabled && mode == b.mode && weight == b.weight && frequency == b.frequency &&
                   damping == b.damping && gain == b.gain && limits == b.limits;
        }
    };

    inline bool ValidMotionTuning(const MotionTuning& value)
    {
        return value.mode >= MotionMode::Auto && value.mode <= MotionMode::Replace &&
               value.weight >= 0.f && value.weight <= 1.f &&
               value.frequency >= .1f && value.frequency <= 30.f &&
               value.damping >= 0.f && value.damping <= 2.f && value.gain >= 0.f && value.gain <= 3.f &&
               glm::all(glm::greaterThanEqual(value.limits, glm::vec3(.0001f))) &&
               glm::all(glm::lessThanEqual(value.limits, glm::vec3(1.5f)));
    }

    // Lengths are measured down from the top of each individual cloth panel.
    // Matching outline sections share the surface's physical domain.
    struct ClothSectionTuning
    {
        float pin = .014f, free = .095f, follow = 1.f, mobility = 1.f;
        bool operator==(const ClothSectionTuning& b) const
        { return pin == b.pin && free == b.free && follow == b.follow && mobility == b.mobility; }
    };

    inline bool ValidClothSectionTuning(const ClothSectionTuning& v)
    {
        return v.pin >= 0.f && v.pin < v.free && v.free <= 2.f &&
               v.follow >= 0.f && v.follow <= 4.f && v.mobility >= 0.f && v.mobility <= 1.f;
    }

    // Hair drive, weight and strand limits stay in MotionTuning. These settings
    // select a strand solver independently from the body and fabric solvers.
    struct HairSettings
    {
        HairSolver solver = HairSolver::Legacy;
        float gravityScale = 1.f, motionAir = 1.f, drag = 1.f, twist = .5f;
        bool selfCollision = true;
        bool surfaceCollision = true;
        float surfaceGap = .002f;
        float cohesion = .55f, shapeMemory = .25f, friction = .3f;
        float responseTime = .030f; // Inertia smoothing time in seconds.
        float sheetStrength = .65f, shearDamping = .5f; // Hybrid guide constraints and relative velocity damping.
        float flowShelter = .5f, flowLift = 0.f; // Hybrid airflow attenuation and upward deflection near the root.
        // Global multiplier for Hybrid elastic restraints, damping and angular stops.
        // Zero leaves anchor positions, segment lengths and collision constraints intact.
        float constraintScale = 1.f;
        bool operator==(const HairSettings& b) const
        {
            return solver == b.solver && gravityScale == b.gravityScale && motionAir == b.motionAir &&
                   drag == b.drag && twist == b.twist && selfCollision == b.selfCollision &&
                   surfaceCollision == b.surfaceCollision && surfaceGap == b.surfaceGap &&
                   cohesion == b.cohesion && shapeMemory == b.shapeMemory &&
                   friction == b.friction && responseTime == b.responseTime &&
                   sheetStrength == b.sheetStrength && shearDamping == b.shearDamping &&
                   flowShelter == b.flowShelter && flowLift == b.flowLift && constraintScale == b.constraintScale;
        }
    };

    inline bool ValidHairSettings(const HairSettings& h)
    {
        return (h.solver == HairSolver::Legacy || IsLiveHair(h.solver) || h.solver == HairSolver::Baked) &&
               h.gravityScale >= 0.f && h.gravityScale <= 4.f && h.motionAir >= 0.f && h.motionAir <= 4.f &&
               h.drag >= 0.f && h.drag <= 4.f && h.twist >= 0.f && h.twist <= 1.f &&
               h.surfaceGap >= 0.f && h.surfaceGap <= .02f &&
               h.cohesion >= 0.f && h.cohesion <= 1.f && h.shapeMemory >= 0.f && h.shapeMemory <= 1.f &&
               h.friction >= 0.f && h.friction <= 1.f && h.responseTime >= 0.f && h.responseTime <= .15f &&
               h.sheetStrength >= 0.f && h.sheetStrength <= 1.f && h.shearDamping >= 0.f && h.shearDamping <= 1.f &&
               h.flowShelter >= 0.f && h.flowShelter <= 1.f && h.flowLift >= 0.f && h.flowLift <= 1.f &&
               h.constraintScale >= 0.f && h.constraintScale <= 1.f;
    }

    struct SecondaryMotionSettings
    {
        std::string asset;
        bool enabled = false, debug = false;
        MotionQuality quality = MotionQuality::Auto;
        MotionSolver solver = MotionSolver::Legacy;
        GarmentMode garment = GarmentMode::Proxy;
        // Dense only. Replace takes over both groups, including their shared joints.
        GarmentDrive garmentDrive = GarmentDrive::Groups;
        GarmentFabric fabric = GarmentFabric::Satin;
        // Sparse scene overrides. Unedited properties continue to use the character preset.
        std::map<std::string, float> clothOverrides;
        ClothCollisionSettings collision;
        bool collisionDebug = false;
        std::map<std::uint32_t, ClothSectionTuning> clothSections;
        std::map<std::uint32_t, ClothPaint> clothPaint;
        std::map<std::uint32_t, PhysicsPaint> physicsPaint;
        bool chainDynamics = false, fittedTissue = false;
        bool HasSoftPaint() const
        {
            for (const auto& item : physicsPaint)
            { if (item.second.kind == PhysicsKind::SoftBody) { return true; } }
            return false;
        }
        MotionTuning hair{true, MotionMode::Auto, 1.f, 2.5f, .6f, .65f, {.7f, .008f, .001f}};
        MotionTuning chest{true, MotionMode::Auto, 1.f, 4.15f, .34f, .48f, {.010f, .005f, .006f}};
        MotionTuning thigh{true, MotionMode::Auto, 1.f, 6.2f, .44f, .5f, {.001f, .005f, .005f}};
        MotionTuning skirt{true, MotionMode::Auto, 1.f, 3.f, .65f, .5f, {.95f, .002f, .001f}};
        MotionTuning train{false, MotionMode::Auto, 1.f, 3.5f, .65f, .65f, {.045f, .008f, .012f}};
        HairSettings hairPhysics;

        // Quality changes transition in-place, preserving particle and animation history.
        bool SameSimulation(const SecondaryMotionSettings& b) const
        {
            return asset == b.asset && enabled == b.enabled && solver == b.solver && garment == b.garment &&
                   garmentDrive == b.garmentDrive && fabric == b.fabric && collision == b.collision &&
                   clothOverrides == b.clothOverrides && clothSections == b.clothSections && clothPaint == b.clothPaint &&
                   physicsPaint == b.physicsPaint && chainDynamics == b.chainDynamics && fittedTissue == b.fittedTissue &&
                   hairPhysics == b.hairPhysics && hair == b.hair && chest == b.chest && thigh == b.thigh &&
                   skirt == b.skirt && train == b.train;
        }

        bool operator==(const SecondaryMotionSettings& b) const
        { return debug == b.debug && collisionDebug == b.collisionDebug && quality == b.quality && SameSimulation(b); }
    };

    struct MotionCollider
    {
        std::uint32_t a, b;
        glm::vec3 offsetA{}, offsetB{};
        float radius;
        std::uint32_t mask = 1;
    };
    struct HairSegment
    {
        // Rest-relative parameters transferred once from the section's render corners.
        float mobility = 1.f, bending = .5f, inertia = 1.f, radius = -1.f;
    };
    struct MotionChain
    {
        std::vector<std::uint32_t> joints; // Includes the last real joint.
        MotionTuning tuning;
        std::uint32_t mask = 1;
        std::vector<HairSegment> segments; // Empty for unpainted guide chains.
        // A single control or a branch at the end of a chain may drive a
        // virtual segment. A true leaf remains a position sample only.
        glm::vec3 virtualTip{0.f};
        bool HasVirtualTip() const { return glm::dot(virtualTip,virtualTip)>0.f; }
        std::size_t Driven() const
        { return joints.empty() || HasVirtualTip() ? joints.size() : joints.size()-1; }
    };
    struct MotionSpring
    {
        std::uint32_t write, sample, axisStart, axisEnd, sideStart, sideEnd;
        bool thigh;
        MotionTuning tuning;
    };
    // A driven surface can indent and drag a fitted volume. Ordinary
    // colliders may be internal attachments and must not apply pressure.
    struct MotionTouch
    {
        MotionCollider shape;
        float friction = .32f;
        float lining = 0.f;
    };
    struct MotionRig
    {
        std::vector<MotionChain> chains;
        std::vector<MotionCollider> colliders;
        std::vector<MotionSpring> springs;
        std::vector<MotionCollider> hairColliders;
        std::vector<MotionTouch> touches;
    };

    struct SecondaryMotionDebug
    {
        // World space. Zero radius for bone segments, nonzero for collision capsules.
        struct Segment { glm::vec3 a, b; float radius; bool hit; };
        struct Point
        {
            glm::vec3 anchor, solved;
            float limit;
            bool hit;
            bool thigh = false;
            int side = 0; // -1 left, +1 right, 0 unknown
            // Mid-thigh axial displacement in metres, deep layer then surface.
            glm::vec2 axialLayers{};
            // Peak normal and tangential contact corrections, in metres.
            glm::vec2 touch{};
        };
        std::vector<Segment> segments;
        std::vector<Point> points;
        std::vector<std::string> groups;
        std::uint64_t steps = 0;
        unsigned activeChains = 0, activeSprings = 0;
        unsigned skirtColumns = 0, trainNodes = 0, simulatedChains = 0, skirtIterations = 0;
        unsigned tissueTets = 0;
        float tissueVolumeError = 0.f; // Relative volume error, 1.0 = 100%.
        unsigned tissueContacts = 0;
        MotionQuality quality = MotionQuality::Auto;
        float blend = 0.f, nearBlend = 0.f;
        unsigned tissuePairContacts = 0; // Active constraints between opposing soft surfaces.
        double solveMs = 0;
    };
}
