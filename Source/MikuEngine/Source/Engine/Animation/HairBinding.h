#pragma once
#include "SecondaryMotion.h"
#include "Engine/AssetManagement/MeshAsset.h"
#include <array>

namespace MIKU
{
    // Along an open seam the nearest offset can be almost tangent to the
    // smooth normal. Its sign is not evidence of an embedded hair root.
    inline float HairBindHeight(float height,float distance2)
    {
        return height*height<.25f*distance2 ? 0.f : height;
    }

    // A root seated just inside the scalp needs the opposite inequality
    // from a lock sliding over it. Keep only the normal component of the
    // correction so a moving facial patch never drags the lock sideways.
    inline glm::vec3 HairRootSeparation(glm::vec3 offset, glm::vec3 normal, float bindHeight,
                                        float attachment, float clearance)
    {
        const float n2=glm::dot(normal,normal);
        if (n2<1.e-12f) { return glm::vec3(0); }
        normal*=glm::inversesqrt(n2);
        const float height=glm::dot(offset,normal);
        const bool inside=attachment>0.f && bindHeight<0.f;
        const float margin=glm::min(clearance,.0006f);
        float gap=inside ? glm::min(margin,-bindHeight) : glm::mix(clearance,margin,attachment);
        const float distance2=glm::dot(offset,offset);
        if (height*height<.25f*distance2)
        {
            // Round the exposed edge of an open surface. A tangent
            // sample within the strand radius still makes contact.
            if (inside || distance2>=gap*gap) { return glm::vec3(0); }
            gap=glm::sqrt(glm::max(0.f,gap*gap-distance2+height*height));
        }
        const float side=inside ? -1.f : 1.f;
        return normal*(side*glm::max(0.f,gap-side*height));
    }

    bool BuildHairPaintLayout(const MeshAsset& mesh, std::uint32_t surface, const SecondaryMotionSettings& settings,
                              std::vector<float>& pins);

    inline std::vector<std::uint32_t> HairGuides(const MeshSkinning& skin, const MotionRig& rig)
    {
        std::vector<std::uint32_t> guide(skin.skeleton.bones.size(), UINT32_MAX);
        for (const auto& chain : rig.chains)
        {
            for (std::size_t i = 1; i <= chain.Driven(); ++i)
            { guide[chain.joints[i - 1]] = chain.joints[i - 1]; }
        }
        // Include the terminal joint and all other indirectly driven children.
        for (const auto id : skin.evaluationOrder)
        {
            const auto parent = skin.skeleton.bones[id].parent;
            if (parent >= 0 && guide[id] == UINT32_MAX) { guide[id] = guide[parent]; }
        }
        return guide;
    }

    inline std::uint32_t FindHairOutline(const MeshAsset& mesh, std::uint32_t surface)
    {
        const auto& info = mesh.info;
        if (surface >= mesh.sections.size() || surface >= info.sectionSlots.size() ||
            info.sectionSlots[surface] >= info.slots.size()) { return UINT32_MAX; }
        const auto outline = info.FindSlot(info.slots[info.sectionSlots[surface]].name + "Outline");
        if (!outline) { return UINT32_MAX; }
        for (std::uint32_t i = 0; i < mesh.sections.size() && i < info.sectionSlots.size(); ++i)
        {
            if (info.sectionSlots[i] == *outline && mesh.sections[i].vertexCount == mesh.sections[surface].vertexCount)
            { return i; }
        }
        return UINT32_MAX;
    }

    // Project the surface parameters to guide segments by lumped rest area and
    // joint influence. This also handles weighted tips, descendants and SDEF.
    inline bool BindHairPaint(const MeshAsset& mesh, const SecondaryMotionSettings& settings,
                              std::uint32_t section, MotionRig& rig, std::vector<MeshSkinning::SectionRange>& mask,
                              std::vector<MeshSkinning::SectionRange>& weights)
    {
        using Id = std::uint32_t;
        if (!mesh.skin || rig.chains.empty()) { return true; }
        const auto& skin = *mesh.skin;
        struct Sample
        {
            double area = 0, mobility = 0, bending = 0, inertia = 0, radius = 0;
        };
        // A local solution uses only its own draw's samples. On a shared
        // solution, combine all painted draws in the same material space.
        std::vector<Sample> samples;
        std::vector<Id> guide;
        bool valid = true;
        for (const auto& [surface, paint] : settings.physicsPaint)
        {
            if (paint.kind != PhysicsKind::Hair) { continue; }
            const Id outline = FindHairOutline(mesh, surface);
            if (section != UINT32_MAX && surface != section && outline != section) { continue; }
            if (surface >= mesh.sections.size() || !ValidPhysicsPaint(paint) ||
                paint.VertexCount() != mesh.sections[surface].vertexCount || paint.topology != PhysicsTopology(mesh, surface))
            {
                valid = false;
                continue;
            }
            if (guide.empty())
            {
                guide = HairGuides(skin, rig);
                samples.resize(guide.size());
            }
            const auto& part = mesh.sections[surface];
            const auto addRange = [](auto& ranges, Id v, float value) {
                if (value >= 1.f) { return; }
                if (!ranges.empty() && ranges.back().first + ranges.back().count == v && ranges.back().physicsWeight == value)
                { ++ranges.back().count; }
                else { ranges.push_back({v, 1, value}); }
            };
            // A back-facing outline can use a different index winding. Match
            // welded reference positions as the paint canvas does.
            std::map<std::array<float,3>, glm::vec2> outlineMask;
            const bool guidePaint=!paint.mask.empty() || !paint.pin.empty() || !paint.stiffness.empty() ||
                                  !paint.inertia.empty() || !paint.thickness.empty();
            const auto key = [&](Id v) {
                const auto& p = skin.bindVertices[v].position;
                return std::array<float,3>{p.x, p.y, p.z};
            };
            float area = 0.f;
            for (Id i = 0; i < part.vertexCount; ++i)
            {
                const auto v = part.firstVertex + i;
                if (i % 3 == 0)
                {
                    const auto& p = skin.referenceVertices;
                    const auto cross = glm::cross(p[v+1].position - p[v].position, p[v+2].position - p[v].position);
                    area = glm::length(cross);
                }
                const float mobility = paint.Value(&PhysicsPaint::mask, i, 1.f) * (1.f - paint.Value(&PhysicsPaint::pin, i, 0.f));
                const auto& w = skin.influences[v];
                bool hair = false;
                for (int k = 0; k < 4; ++k)
                {
                    if (w.weights[k] <= 0.f || guide[w.joints[k]] == UINT32_MAX) { continue; }
                    hair = true;
                    // A local output weight must never change neighbouring
                    // pixels by changing the shared guide or its bake key.
                    if (!guidePaint) { break; }
                    const double a = area * w.weights[k];
                    auto& s = samples[guide[w.joints[k]]];
                    s.area += a;
                    s.mobility += a * mobility;
                    s.bending += a * paint.Value(&PhysicsPaint::stiffness, i, .5f);
                    s.inertia += a * paint.Value(&PhysicsPaint::inertia, i, 1.f);
                    s.radius += a * paint.Value(&PhysicsPaint::thickness, i, settings.hair.limits.y);
                }
                // Interpolate pins at render resolution. A patch smaller than
                // one guide span must still be exactly stationary at full pin.
                const float weight=paint.Value(&PhysicsPaint::motionWeight,i,1.f);
                if (!hair || (mobility >= 1.f && weight >= 1.f)) { continue; }
                if (section != outline || outline == UINT32_MAX)
                { addRange(mask,v,mobility); addRange(weights,v,weight); }
                if (outline != UINT32_MAX) { outlineMask.emplace(key(v),glm::vec2(mobility,weight)); }
            }
            if (!outlineMask.empty())
            {
                const auto& edge = mesh.sections[outline];
                for (Id i = 0; i < edge.vertexCount; ++i)
                {
                    const auto v = edge.firstVertex + i;
                    const auto it = outlineMask.find(key(v));
                    if (it != outlineMask.end())
                    { addRange(mask,v,it->second.x); addRange(weights,v,it->second.y); }
                }
            }
        }
        if (samples.empty()) { return valid; }
        for (auto& chain : rig.chains)
        {
            for (std::size_t i = 1; i <= chain.Driven(); ++i)
            {
                const auto& s = samples[guide[chain.joints[i-1]]];
                if (!(s.area > 0)) { continue; }
                if (chain.segments.empty()) { chain.segments.resize(chain.Driven()); }
                chain.segments[i-1] = {float(s.mobility / s.area), float(s.bending / s.area),
                                        float(s.inertia / s.area), float(s.radius / s.area)};
            }
        }
        return valid;
    }
}
