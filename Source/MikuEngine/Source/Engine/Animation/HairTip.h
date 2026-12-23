#pragma once
#include "MeshSkinning.h"
#include "SecondaryMotion.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace MIKU
{
    struct HairTip
    {
        std::uint32_t joint;
        glm::vec3 offset; // joint local. Transform as a point, with w = 1.
    };

    // An isolated joint or a fork can have a well-defined skinned lever arm
    // even when no single child provides its direction. Do not modify the rig.
    inline std::vector<HairTip> BuildHairTips(const MeshSkinning& skin, const std::vector<std::uint32_t>& singletons)
    {
        using V = glm::vec3;
        struct Sample { V arm; float radius, weight, area; };
        struct Cluster
        {
            std::uint32_t joint;
            V origin;
            glm::mat3 toLocal;
            std::vector<Sample> samples;
            float peak = 0.f;
        };
        std::vector<HairTip> result;
        const auto& bones = skin.skeleton.bones;
        const auto count = skin.influences.size();
        if (singletons.empty() || !count) { return result; }
        const bool reference = skin.referenceGlobals.size()==bones.size() && skin.referenceVertices.size()==count;
        const auto& vertices = reference ? skin.referenceVertices : skin.bindVertices;
        if (vertices.size()!=count) { return result; }

        std::vector<std::size_t> lookup(bones.size(), SIZE_MAX);
        std::vector<Cluster> clusters;
        for (auto id : singletons)
        {
            if (id>=bones.size() || lookup[id]!=SIZE_MAX) { continue; }
            const auto& frame = reference ? skin.referenceGlobals[id] : bones[id].inverseBind;
            const float determinant = glm::determinant(glm::mat3(frame));
            if (!std::isfinite(determinant) || std::abs(determinant)<1.e-12f) { continue; }
            const auto inverse = glm::inverse(frame);
            const V origin((reference ? frame : inverse)[3]);
            lookup[id] = clusters.size();
            clusters.push_back({id,origin,glm::mat3(reference ? inverse : frame),{}});
        }
        if (clusters.empty()) { return result; }

        // Render data consists of expanded triangles. Integrate over rest
        // surface area so extra tessellation doesn't steer the virtual bone.
        float area = 0.f;
        for (std::size_t i=0; i<count; ++i)
        {
            const auto& influence = skin.influences[i];
            const V p = vertices[i].position;
            if (i%3==0 && count%3==0)
            {
                area = glm::length(glm::cross(vertices[i+1].position-p,vertices[i+2].position-p));
                if (!std::isfinite(area)) { area=0.f; }
            }
            for (int k=0; k<4; ++k)
            {
                const auto id = influence.joints[k];
                const float w = influence.weights[k];
                if (!(w>0.f) || !std::isfinite(w) || id>=lookup.size() || lookup[id]==SIZE_MAX) { continue; }
                auto& c = clusters[lookup[id]];
                const V arm = p-c.origin;
                const float r = glm::length(arm);
                if (!(r>1.e-6f) || !std::isfinite(r)) { continue; }
                c.samples.push_back({arm,r,w,area});
                c.peak = (std::max)(w,c.peak);
            }
        }

        for (auto& c : clusters)
        {
            auto& samples = c.samples;
            // A relative threshold retains guide bones sharing their entire
            // surface with a parent while filtering weak neighbouring weights.
            samples.erase(std::remove_if(samples.begin(),samples.end(),[&](const Sample& s) {
                return s.weight<.35f*c.peak;
            }),samples.end());
            if (samples.empty()) { continue; }
            const auto middle = samples.begin()+samples.size()/2;
            std::nth_element(samples.begin(),middle,samples.end(),[](const Sample& a, const Sample& b) {
                return a.radius<b.radius;
            });
            const float radius = middle->radius;
            const bool useArea = std::any_of(samples.begin(),samples.end(),[](const Sample& s){ return s.area>0.f; });
            glm::dvec3 sum(0.);
            double mass = 0.;
            for (const auto& s : samples)
            {
                // Downweight isolated skinning errors before taking the
                // centroid. Bound both the lever and a long triangle's area.
                const double robust = (std::min)(1.,2.*radius/s.radius);
                const double w = s.weight*s.weight * (useArea ? s.area : 1.f) * robust*robust*robust;
                sum += w*glm::dvec3(s.arm);
                mass += w;
            }
            if (!(mass>0.)) { continue; }
            const V lever(sum/mass);
            // Opposing lobes with no preferred direction are ambiguous.
            if (!(glm::length(lever)>(std::max)(1.e-6f,.05f*radius))) { continue; }
            const V offset = c.toLocal*lever;
            const float length = glm::length(offset);
            if (std::isfinite(length) && length>1.e-6f) { result.push_back({c.joint,offset}); }
        }
        return result;
    }

    // A shared pivot is not a terminal sample even when the input splits
    // the hair into independent chains at that joint. Use the centroid of
    // active daughter roots so neither branch owns the other's rotation.
    inline void BindHairForks(const MeshSkinning& skin,std::vector<MotionChain>& chains)
    {
        struct Fork { glm::vec3 sum{0.f}; float length=0.f; unsigned count=0; };
        std::vector<Fork> roots(skin.skeleton.bones.size());
        for (const auto& c:chains)
        {
            if (!c.Driven()) { continue; }
            const auto& bone=skin.skeleton.bones[c.joints.front()];
            if (bone.parent<0) { continue; }
            const glm::vec3 offset(bone.localBind[3]);
            const float length=glm::length(offset);
            if (!(length>1.e-6f)) { continue; }
            auto& fork=roots[bone.parent];
            fork.sum+=offset;
            fork.length+=length;
            ++fork.count;
        }
        for (auto& c:chains)
        {
            // Singleton guides initially use a skin centroid. At a fork the
            // centroid can point into the neck even though both daughters
            // clear it. Prefer their common arm, keeping skin as a fallback.
            if (c.joints.empty() || (c.joints.size()>1 && c.HasVirtualTip())) { continue; }
            const auto& fork=roots[c.joints.back()];
            // Symmetric, opposing lobes have no unique bending axis.
            if (fork.count>=2 && glm::length(fork.sum)>.05f*fork.length)
            { c.virtualTip=fork.sum/float(fork.count); }
        }

        // Some locks end in a real, weighted joint with no child. Only
        // extend a guide if skin continues past the last pivot. A terminal
        // marker with no material beyond it remains a position sample.
        const auto& bones=skin.skeleton.bones;
        std::vector<bool> leaf(bones.size(),true);
        for (const auto& b : bones) { if (b.parent>=0) { leaf[b.parent]=false; } }
        std::vector<std::uint32_t> candidates;
        for (const auto& c : chains)
        {
            // Require two authored spans. A single span has no internal
            // bending joint and its short free end otherwise acts as a
            // second, unstable hinge under the parent load.
            if (c.joints.size()>2 && !c.HasVirtualTip() && leaf[c.joints.back()])
            { candidates.push_back(c.joints.back()); }
        }
        for (const auto& tip : BuildHairTips(skin,candidates))
        {
            const auto& b=bones[tip.joint];
            const glm::vec3 arm=glm::mat3(b.localBind)*tip.offset;
            const glm::vec3 incoming(b.localBind[3]);
            if (glm::dot(arm,incoming)<=.25f*glm::dot(incoming,incoming)) { continue; }
            for (auto& c : chains)
            {
                if (!c.joints.empty() && c.joints.back()==tip.joint)
                { c.virtualTip=tip.offset; break; }
            }
        }
    }

    // A short pivot may carry much longer locks, including guides from
    // another root or a hand-authored chain. A rotation at this pivot moves
    // all downstream tips. Limit its swing and angular rate in proportion to
    // its own span divided by the longest supported arc. Arc length bounds
    // the lever even when a curved lock straightens during motion.
    inline void LimitHairGuideLevers(const MeshSkinning& skin, std::vector<MotionChain>& chains)
    {
        const auto& bones=skin.skeleton.bones;
        const auto& rest=skin.referenceGlobals;
        if (chains.empty() || rest.size()!=bones.size()) { return; }
        const auto span=[&](std::uint32_t a,std::uint32_t b) {
            return glm::distance(glm::vec3(rest[a][3]),glm::vec3(rest[b][3]));
        };
        // A negative reach marks a subtree without any active hair guides.
        std::vector<float> reach(bones.size(),-1.f);
        for (const auto& chain : chains)
        {
            const auto tip=chain.joints.back();
            reach[tip]=glm::length(glm::mat3(rest[tip])*chain.virtualTip);
        }
        for (auto it=skin.evaluationOrder.rbegin();it!=skin.evaluationOrder.rend();++it)
        {
            const auto i=*it;
            const auto p=bones[i].parent;
            if (p<0 || reach[i]<0.f) { continue; }
            reach[p]=(std::max)(reach[p],reach[i]+span(i,static_cast<std::uint32_t>(p)));
        }
        for (auto& chain : chains)
        {
            const auto& joints=chain.joints;
            const auto total=reach[joints.front()];
            float own=glm::length(glm::mat3(rest[joints.back()])*chain.virtualTip);
            for (size_t i=joints.size()-1;i>0;--i) { own+=span(joints[i],joints[i-1]); }
            if (total>own)
            { chain.tuning.limits.x=(std::max)(.0001f,chain.tuning.limits.x*(own/total)); }
        }
    }
}
