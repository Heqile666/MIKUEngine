#pragma once
#include "ClothPaint.h"
#include <string>

namespace MIKU
{
    struct MeshAsset;
    struct ClothPaintLayout;
    enum class PhysicsKind { SoftBody, Hair, Chain };
    inline constexpr const char* PhysicsKindNames[] = {"SoftBody", "Hair", "Chain"};

    // Same corner order and sparse inheritance rules as ClothPaint. A section
    // can carry both garment data and, for example, its metal attachments.
    struct PhysicsPaint
    {
        using Values = std::vector<float>;
        using Channel = Values PhysicsPaint::*;
        PhysicsKind kind = PhysicsKind::SoftBody;
        std::uint64_t topology = 0;
        Values mask, pin, stiffness, volume, damping, density, maxDistance, thickness, inertia, angle;
        // Local result blend, independent of guide mass and authored track masks.
        Values motionWeight;
        float Value(Channel member, std::size_t i, float fallback) const
        {
            const auto& v = this->*member;
            return i < v.size() && v[i] >= 0.f ? v[i] : fallback;
        }
        std::size_t VertexCount() const;
        bool Empty() const { return VertexCount() == 0; }
        void Compact();
        bool operator==(const PhysicsPaint& b) const;
    };
    struct PhysicsPaintChannelSpec
    {
        const char* name;
        PhysicsPaint::Channel values;
        float minimum, maximum, initial;
        unsigned kinds;
        bool Applies(PhysicsKind kind) const
        { return unsigned(kind) < 3 && (kinds & (1u << unsigned(kind))) != 0; }
        bool Accepts(float v) const { return v >= minimum && v <= maximum; }
        float Default(PhysicsKind kind) const
        {
            if (values == &PhysicsPaint::mask && kind == PhysicsKind::SoftBody) { return 0.f; }
            if (values == &PhysicsPaint::thickness && kind == PhysicsKind::Hair) { return .008f; }
            return initial;
        }
    };
    // Distances use metres. Density and inertia are multipliers. Bits 1/2/4
    // select tissue, hair and chain respectively.
    inline constexpr PhysicsPaintChannelSpec PhysicsPaintChannels[] = {
        {"mask", &PhysicsPaint::mask, 0.f, 1.f, 1.f, 7},
        {"pin", &PhysicsPaint::pin, 0.f, 1.f, 0.f, 7},
        {"stiffness", &PhysicsPaint::stiffness, 0.f, 1.f, .5f, 3},
        {"volume", &PhysicsPaint::volume, 0.f, 1.f, .8f, 1},
        {"damping", &PhysicsPaint::damping, 0.f, 2.f, .4f, 5},
        {"density", &PhysicsPaint::density, .05f, 5.f, 1.f, 5},
        {"maxDistance", &PhysicsPaint::maxDistance, 0.f, .48f, .035f, 1},
        {"thickness", &PhysicsPaint::thickness, .0001f, .05f, .004f, 7},
        {"inertia", &PhysicsPaint::inertia, 0.f, 3.f, 1.f, 2},
        {"angle", &PhysicsPaint::angle, 0.f, 3.14159265f, 1.f, 4},
        {"motionWeight", &PhysicsPaint::motionWeight, 0.f, 1.f, 1.f, 2}
    };
    inline bool PhysicsPaint::operator==(const PhysicsPaint& b) const
    {
        if (kind != b.kind || topology != b.topology) { return false; }
        for (const auto& c : PhysicsPaintChannels) { if (this->*c.values != b.*c.values) { return false; } }
        return true;
    }
    inline std::size_t PhysicsPaint::VertexCount() const
    {
        for (const auto& c : PhysicsPaintChannels)
        { if (!(this->*c.values).empty()) { return (this->*c.values).size(); } }
        return 0;
    }
    inline void PhysicsPaint::Compact()
    {
        for (const auto& c : PhysicsPaintChannels)
        {
            auto& v = this->*c.values;
            if (std::all_of(v.begin(), v.end(), [](float f) { return f == ClothPaint::Unpainted; })) { v.clear(); }
        }
    }
    inline bool ValidPhysicsPaint(const PhysicsPaint& paint)
    {
        const auto n = paint.VertexCount();
        if (!paint.topology || !n || n > MaxClothPaintVertices || n % 3) { return false; }
        for (const auto& c : PhysicsPaintChannels)
        {
            const auto& data = paint.*c.values;
            if (data.empty()) { continue; }
            if (data.size() != n || !c.Applies(paint.kind)) { return false; }
            bool authored = false;
            for (float v : data)
            {
                if (v == ClothPaint::Unpainted) { continue; }
                if (!c.Accepts(v)) { return false; }
                authored = true;
            }
            if (!authored) { return false; }
        }
        return true;
    }
    std::uint64_t PhysicsTopology(const MeshAsset&, std::uint32_t surface);
    bool BuildPhysicsPaintLayout(const MeshAsset&, std::uint32_t surface, ClothPaintLayout&, std::string& error);
}
