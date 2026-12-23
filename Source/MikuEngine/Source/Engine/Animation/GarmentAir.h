#pragma once
#include "MeshSkinning.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace MIKU
{
    // A planted sole sliding in model space reveals the ground speed missing
    // from an in-place locomotion clip. Return only that missing airflow.
    // World motion already enters the solver through previousToCurrent.
    class GarmentAir
    {
        using V = glm::vec3;
        struct Support
        {
            std::uint32_t joint;
            glm::vec4 local; // inverse bind applied to the sole's weighted centroid
            float height;
            V previous{};
        };
        std::array<Support, 8> supports{};
        std::size_t count = 0;
        float height = 0.f;
        V air{0.f};
        float airborne = 0.f;
        bool seeded = false;

        static bool Finite(V p) { return std::isfinite(glm::dot(p,p)); }

    public:
        void Bind(const MeshSkinning& skin)
        {
            *this = GarmentAir{};
            const auto& vertices = skin.bindVertices;
            if (vertices.empty() || vertices.size()!=skin.influences.size()) { return; }
            float bottom = vertices.front().position.y, top = bottom;
            for (const auto& v : vertices)
            {
                bottom = (std::min)(bottom,v.position.y);
                top = (std::max)(top,v.position.y);
            }
            height = top-bottom;
            if (!(height>0.f) || !std::isfinite(height)) { return; }

            // Look for load-bearing skin influences rather than low joints.
            // Unweighted IK targets and accessory bones can be below the feet.
            const auto& bones = skin.skeleton.bones;
            struct Candidate { V sum{0.f}; float weight=0.f; };
            std::vector<Candidate> candidates(bones.size());
            for (std::size_t i=0; i<vertices.size(); ++i)
            {
                const auto p = vertices[i].position;
                if (p.y > bottom+.015f*height) { continue; }
                const auto& w = skin.influences[i];
                for (int j=0; j<4; ++j)
                {
                    if (!(w.weights[j]>0.f) || w.joints[j]>=bones.size()) { continue; }
                    auto& c = candidates[w.joints[j]];
                    c.sum += p*w.weights[j];
                    c.weight += w.weights[j];
                }
            }
            float threshold = 0.f;
            while (count < supports.size())
            {
                const auto best = std::max_element(candidates.begin(),candidates.end(),
                    [](const Candidate& a,const Candidate& b) { return a.weight < b.weight; });
                if (best==candidates.end() || !(best->weight>threshold)) { break; }
                if (count==0) { threshold = best->weight*.33f; }
                const auto j = static_cast<std::uint32_t>(best-candidates.begin());
                const auto center = best->sum / best->weight;
                best->weight = 0.f;
                supports[count++] = {j,bones[j].inverseBind*glm::vec4(center,1.f),center.y};
            }
        }

        // These sole samples come from the whole skin, not the cropped
        // collision mesh. Hash only the immutable inputs used by Sample.
        template<class Append> void AppendBindingKey(const Append& append) const
        {
            append(static_cast<std::uint32_t>(count));
            if (count<2) { return; }
            append(height);
            for (std::size_t i=0; i<count; ++i)
            {
                const auto& s=supports[i];
                append(s.joint);
                append(s.local.x); append(s.local.y); append(s.local.z); append(s.local.w);
                append(s.height);
            }
        }

        V Sample(const std::vector<glm::mat4>& globals, const glm::mat4& previousToCurrent, float dt)
        {
            // Require relative articulation, so a platform moving an entire
            // static mesh cannot create wind a second time.
            if (count<2) { return V(0.f); }
            bool reset = !seeded || !(dt>1.e-6f && dt<=.1f) ||
                         !Finite(V(previousToCurrent[3])) || glm::length(V(previousToCurrent[3]))>.5f*height;
            V sum(0.f), first(0.f);
            unsigned planted=0;
            bool articulated=false;
            for (std::size_t i=0; i<count; ++i)
            {
                auto& support = supports[i];
                if (support.joint>=globals.size()) { seeded=false; return air=V(0.f); }
                const V p(globals[support.joint]*support.local);
                if (!Finite(p)) { seeded=false; return air=V(0.f); }
                const V previous=support.previous;
                support.previous=p;
                if (reset) { continue; }
                V v=(p-previous)/dt;
                if (glm::length(p-previous)>.4f*height) { reset=true; continue; }
                if (i==0) { first=v; }
                else if (glm::length(v-first)>.05f*height) { articulated=true; }
                if (std::abs(p.y-support.height)>.015f*height || std::abs(v.y)>.3f*height) { continue; }
                v.y=0.f;
                const float speed=glm::length(v);
                if (speed>8.f*height) { continue; }
                ++planted;
                if (speed<.05f*height) { continue; }
                // Project real root travel onto the inferred gait. Lateral
                // platform motion should neither add wind nor steer it.
                const V travel=(previous-V(previousToCurrent*glm::vec4(previous,1.f)))/dt;
                sum+=v*std::clamp(1.f+glm::dot(travel,v)/glm::dot(v,v),0.f,1.f);
            }
            seeded=true;
            if (reset || !Finite(sum)) { airborne=0.f; return air=V(0.f); }
            air=glm::mat3(previousToCurrent)*air;
            air.y=0.f;
            if (!Finite(air)) { air=V(0.f); }
            if (planted)
            {
                airborne=0.f;
                const V observed=articulated ? sum/float(planted) : V(0.f);
                air=glm::mix(air,observed,1.f-std::exp(-dt/.045f));
            }
            else
            {
                // Do not mistake the forward foot swing for reversed wind.
                // Bridge short flight phases, then let the estimate decay.
                airborne+=dt;
                if (airborne>.25f) { air*=std::exp(-dt/.12f); }
            }
            if (glm::length(air)<.005f*height) { air=V(0.f); }
            return air;
        }
    };
}
