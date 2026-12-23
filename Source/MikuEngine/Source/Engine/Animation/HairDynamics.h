#pragma once
#include "SecondaryMotion.h"
#include <glm/gtc/constants.hpp>
#include <glm/gtc/quaternion.hpp>
#include <algorithm>
#include <cmath>

namespace MIKU
{
    // Differentiate a band-limited velocity for inertial loading. Keep the
    // exact animated position and velocity for FK and the moving frame.
    inline glm::vec3 HairImpulse(glm::vec3 speed,glm::vec3& filtered,float dt,float tau)
    {
        const auto dv=(speed-filtered)*(tau>0.f ? -std::expm1(-dt/tau) : 1.f);
        filtered+=dv;
        return dv;
    }

    // Position-level Coulomb friction in the moving contact frame. A guide
    // sliding on an animated arm should follow the arm only up to mu*N.
    inline glm::vec3 HairContactStep(glm::vec3 n,float depth,glm::vec3 travel,float friction)
    {
        const auto tangent=travel-n*glm::dot(travel,n);
        const float slip=glm::length(tangent);
        return n*depth-tangent*(std::min)(1.f,friction*depth/(slip+1.e-8f));
    }

    // Reference porous lock. Air drag is a multiplier on the cross-flow
    // coefficient of a cylinder, 0.5 * rho * Cd * diameter / linear mass.
    // Keep this independent of the artist's contact padding.
    inline float HairDrag(float dt,float scale,const HairSettings& settings)
    {
        constexpr float airDensity=1.2f, cd=1.1f, diameter=.016f, linearMass=.003f;
        return .5f*airDensity*cd*diameter/linearMass * settings.drag*dt/scale;
    }

    // A skinned lock stands in for many fibres. Integrate their mean local
    // orientation before decimating to the display rate. Head motion stays
    // exact and the averaged frame never feeds energy back into the solver.
    inline glm::quat HairFrame(glm::quat previous,glm::quat turn,float dt,float tau)
    {
        if (!(tau>0.f)) { return turn; }
        return glm::normalize(glm::slerp(previous,turn,-std::expm1(-dt/tau)));
    }

    // A guide represents a bundle rather than an isolated fibre. Exchange
    // momentum over a compact neighbourhood, and penalise compression of
    // the bundle cross section. No attraction towards rest positions.
    class HairBundle
    {
        using V=glm::vec3;
        struct Node
        {
            V *x, bind, tangent, displacement, diff, pressure;
            size_t guide;
            float radius, mobility, sum;
        };
        std::vector<Node> nodes;
    public:
        void Clear() { nodes.clear(); }
        void Add(V& x,V old,V bind,V axis,size_t chain,float length,float radius,float mobility)
        {
            if (mobility<=0.f || !(radius>0.f)) { return; }
            const float support=(std::max)(radius*3.f,(std::min)(length*.7f,radius*12.f));
            nodes.push_back({&x,bind,axis,x-old,V(0),V(0),chain,support,mobility,0.f});
        }
        void Solve(float dt,const HairSettings& settings)
        {
            if (nodes.empty() || !(settings.cohesion>0.f)) { return; }
            // Deterministic sweep. Accumulate Jacobi updates so that permuting
            // authored guides cannot favour either side of a parting.
            std::stable_sort(nodes.begin(),nodes.end(),[](const Node& a,const Node& b) {
                return a.x->x-a.radius < b.x->x-b.radius;
            });
            for (size_t i=0;i<nodes.size();++i)
            {
                auto& a=nodes[i];
                for (size_t j=i+1;j<nodes.size();++j)
                {
                    auto& b=nodes[j];
                    const float support=a.radius+b.radius;
                    const V d=*b.x-*a.x;
                    if (d.x>support) { break; }
                    if (a.guide==b.guide) { continue; }
                    const float r2=glm::dot(d,d)/(support*support);
                    if (!(r2<1.f)) { continue; }
                    const float align=(std::max)(0.f,glm::dot(a.tangent,b.tangent));
                    const float kernel=(1.f-r2)*(1.f-r2)*align;
                    const float wa=kernel*a.mobility/(a.mobility+b.mobility);
                    const float wb=kernel-wa;
                    const V dv=b.displacement-a.displacement;
                    a.diff+=wa*dv; b.diff-=wb*dv;
                    a.sum+=kernel; b.sum+=kernel;
                    if (!settings.selfCollision) { continue; }
                    const float rest=(std::min)(glm::distance(a.bind,b.bind),support*.65f);
                    const float distance=std::sqrt(r2)*support;
                    if (distance<rest && distance>1.e-7f)
                    {
                        const V pressure=d*((rest-distance)/distance);
                        a.pressure-=wa*pressure; b.pressure+=wb*pressure;
                    }
                }
            }
            // Scale only velocity sharing. Contact pressure is independent
            // of the Hybrid elasticity experiment.
            const float k=settings.solver==HairSolver::Hybrid ? settings.constraintScale : 1.f;
            const float diffuse=-std::expm1(-dt*55.f*settings.cohesion*k);
            const float pressure=dt*dt*900.f*settings.cohesion;
            for (auto& n : nodes)
            { *n.x+=(diffuse*n.diff+pressure*n.pressure)/(std::max)(1.f,n.sum); }
        }
    };

    // The cone is geometric. Applying it to an already valid iterate must
    // leave that iterate unchanged, irrespective of the number of sweeps.
    inline float HairCone(const MotionTuning& tuning,float length,float radius)
    { return tuning.limits.x*(std::min)(1.f,length/(16.f*radius+1.e-7f)); }

    inline glm::quat HairCurvature(glm::quat candidate,float angle)
    {
        // Limit the curvature of the whole ribbon, including roll. A short,
        // wide guide cannot turn as far as a long one without folding the
        // skinned inside edge back through its own inverted outline.
        const float rotation=2.f*std::atan2(glm::length(glm::vec3(candidate.x,candidate.y,candidate.z)),
                                            std::abs(candidate.w));
        if (rotation>angle)
        { candidate=glm::normalize(glm::slerp(glm::quat(1,0,0,0),candidate,angle/rotation)); }
        return candidate;
    }

    // The last accepted frame is constant throughout the solve. Project
    // into its admissible arc without repeatedly dissipating velocity.
    inline glm::quat HairTurn(glm::quat previous,glm::quat candidate,float dt,float frequency,float angle)
    {
        const auto relative=glm::conjugate(previous)*candidate;
        const float arc=2.f*std::atan2(glm::length(glm::vec3(relative.x,relative.y,relative.z)),std::abs(relative.w));
        const float step=glm::two_pi<float>()*frequency*angle*dt;
        if (arc<=step || !(arc>1.e-8f)) { return candidate; }
        return glm::normalize(glm::slerp(previous,candidate,step/arc));
    }
}
