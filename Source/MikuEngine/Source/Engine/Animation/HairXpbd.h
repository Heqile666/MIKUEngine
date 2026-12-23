#pragma once
#include "HairObstacles.h"
#include "MeshSkinning.h"
#include "HairDynamics.h"
#include "SecondaryMotion.h"
#include <glm/gtc/constants.hpp>
#include <glm/gtc/quaternion.hpp>
#include <algorithm>
#include <cmath>
#include <vector>

namespace MIKU
{
    // Per-instance guide simulation. Particles live in world space, while
    // offsets are post-rotations in the joint's unscaled local frame.
    class HairXpbd
    {
        using V = glm::vec3;
        using M = glm::mat3;
        using Q = glm::quat;
        using Index = std::size_t;
        using Segment = SecondaryMotionDebug::Segment;
        static constexpr Index None = ~Index(0);

        struct Point
        {
            // History relative to the moving animated target. Keep the last
            // material frame as well as the centreline for axial inertia.
            V target{0.f}, speed{0.f}, offset{0.f}, velocity{0.f};
            V old{0.f}, filteredSpeed{0.f}, freeVelocity{0.f};
            V tangent{0.f}, normal{0.f};
            std::uint32_t joint = UINT32_MAX;
            bool seeded = false;

            V x{0.f}, bind{0.f}, axis{0.f}, followLambda{0.f}, bendLambda{0.f};
            M frame{1.f}, inverse{1.f}, delta{1.f}, undo{1.f};
            Q swing{1.f,0.f,0.f,0.f};
            Q turn{1.f,0.f,0.f,0.f}, meanTurn{1.f,0.f,0.f,0.f};
            float length = 0.f, radius = 0.f, massInv = 0.f, arc = 0.f;
            float followAlpha = 0.f, bendAlpha = 0.f, twistMemory = 0.f;
            bool hit = false;
        };
        struct Guide
        {
            Index first, last, chain;
            Index ancestor = None, depth = 0;
        };
        struct Bounds { V lo, hi; Index end, chain; };
        std::vector<Point> points;
        std::vector<Guide> guides;
        std::vector<Index> owner;
        std::vector<Bounds> bounds;
        std::vector<Segment> capsules, lastCapsules;
        HairBundle bundle;

        static bool Finite(V x) { return std::isfinite(glm::dot(x,x)); }
        static float Scale(const M& m)
        {
            return (std::max)({glm::length(m[0]),glm::length(m[1]),glm::length(m[2])});
        }
        static V Unit(V x, V fallback)
        {
            const float d = glm::dot(x,x);
            return d > 1.e-14f && std::isfinite(d) ? x/std::sqrt(d) : fallback;
        }
        static V Normal(V axis)
        {
            return glm::normalize(glm::cross(axis, std::abs(axis.y)<.9f ? V(0,1,0) : V(1,0,0)));
        }
        static V ClampLength(V v, float limit)
        {
            const float d = glm::length(v);
            return d > limit ? v * (limit/d) : v;
        }

        // XPBD vector constraint against a kinematic goal. Alpha is the
        // compliance divided by h^2. Multipliers survive all sweeps of a step.
        static void Attach(Point& p, V goal, float alpha, V& lambda)
        {
            const V dl = (goal - p.x - alpha * lambda) / (p.massInv + alpha);
            lambda += dl;
            p.x += p.massInv * dl;
        }

        static void Predict(Point& p, const Point& root, const HairSegment& paint, const MotionTuning& tuning,
                            const HairSettings& settings, V air, V accelerationStep, float h, float scale)
        {
            // Increase the effective free length along the guide. A painted
            // pin stiffens the attachment, without applying the render mask twice.
            const float w = p.massInv;
            if (w <= 0.f) { p.x = p.target; p.freeVelocity=V(0); return; }
            const float soft = 1.f / std::sqrt(1.f + 3.f * p.arc);
            const float omega = glm::two_pi<float>() * tuning.frequency * soft;
            const float pin = (1.f-w) / (std::max)(.01f, w);
            const float bend = glm::two_pi<float>() * tuning.frequency * (.8f + 6.4f*paint.bending*paint.bending);
            const float follow=omega*omega*settings.shapeMemory + 1600.f*pin*pin;
            p.followAlpha = follow>0.f ? w / (follow * h*h) : 0.f;
            p.bendAlpha = w / (bend*bend * h*h);
            p.twistMemory = std::exp(-h * bend * .4f);

            // Only missing airflow is supplied by the caller. Use the actual
            // segment world velocity for translation and the normal component
            // of relative wind for cross-flow. Implicit drag cannot overshoot.
            const V axis = Unit(p.tangent, Unit(p.target-root.target, V(0,-1,0)));
            V v = p.velocity - tuning.gain * paint.inertia * ClampLength(accelerationStep, 80.f*scale*h);
            const V relative = air - .5f * (p.filteredSpeed + v + root.filteredSpeed + root.velocity);
            const V axial = axis * glm::dot(relative, axis);
            const V across = relative - axial;
            const float drag = HairDrag(h,scale,settings);
            const float k = drag * glm::length(across);
            const float skin = .06f * drag * glm::length(axial);
            v += across * (k/(1.f+k)) + axial * (skin/(1.f+skin));
            v.y -= 9.81f * settings.gravityScale * scale * h;
            v /= 1.f + 2.f*tuning.damping*omega*h;
            p.freeVelocity=v;
            p.x = p.target + p.offset + h*v;
        }

        // Closest material coordinates, including degenerate body spheres.
        static glm::vec2 Closest(V a, V b, V c, V d)
        {
            const V u=b-a, v=d-c, r=a-c;
            const float uu=glm::dot(u,u), vv=glm::dot(v,v), uv=glm::dot(u,v);
            const float ur=glm::dot(u,r), vr=glm::dot(v,r), det=uu*vv-uv*uv;
            float s = det > 1.e-6f*uu*vv ? std::clamp((uv*vr-vv*ur)/det,0.f,1.f) : .5f;
            const float t = vv>1.e-14f ? std::clamp((vr + s*uv)/vv,0.f,1.f) : 0.f;
            s = uu>1.e-14f ? std::clamp((t*uv-ur)/uu,0.f,1.f) : 0.f;
            return {s,t};
        }

        // Unilateral zero-compliance contact. Distribute the impulse over the
        // four endpoints using the gradients of the segment separation.
        static void Separate(Point& a, Point& b, Point& c, Point& d, bool body,float friction)
        {
            auto st = Closest(a.x,b.x,c.x,d.x);
            // An immovable attachment can lie inside a scalp capsule. Its
            // endpoint may still be moved even when the nearest point cannot.
            if (body && !a.massInv && st.x<.05f)
            {
                st = Closest(b.x,b.x,c.x,d.x);
                st.x = 1.f;
            }
            const float s=st.x, t=st.y;
            const V diff = glm::mix(a.x,b.x,s) - glm::mix(c.x,d.x,t);
            const float distance = glm::length(diff);
            float gap = b.radius + d.radius;
            if (!(distance < gap)) { return; }
            const V bind = glm::mix(a.bind,b.bind,s) - glm::mix(c.bind,d.bind,t);
            // Adjacent authored locks may intentionally overlap in the bind
            // pose. Don't drive them apart to the full painted diameter.
            if (!body) { gap = (std::min)(gap, glm::length(bind)); }
            if (!(distance < gap)) { return; }
            const float wa=a.massInv*(1.f-s), wb=b.massInv*s, wc=c.massInv*(1.f-t), wd=d.massInv*t;
            const float inv = wa*(1.f-s)+wb*s+wc*(1.f-t)+wd*t;
            if (!(inv>1.e-8f)) { return; }
            const V n = Unit(diff,Unit(bind,Normal(Unit(b.x-a.x,V(0,-1,0)))));
            const V travel=diff-(glm::mix(a.old,b.old,s)-glm::mix(c.old,d.old,t));
            const V correction = HairContactStep(n,gap-distance,travel,friction)/(std::max)(inv,.0625f);
            a.x += wa*correction; b.x += wb*correction;
            c.x -= wc*correction; d.x -= wd*correction;
            b.hit = d.hit = true;
        }

        void Contacts(const MotionRig& rig, const HairSettings& settings)
        {
            bounds.clear();
            for (const auto& g : guides)
            {
                for (Index i=g.first+1; i<=g.last; ++i)
                {
                    const Point& a=points[i-1], &b=points[i];
                    bounds.push_back({glm::min(a.x,b.x)-V(b.radius), glm::max(a.x,b.x)+V(b.radius), i,g.chain});
                }
            }
            if (settings.selfCollision)
            {
                // Sweep and prune instead of testing every pair of guides.
                std::sort(bounds.begin(),bounds.end(),[](const Bounds& a, const Bounds& b) {
                    return a.lo.x == b.lo.x ? a.end < b.end : a.lo.x < b.lo.x;
                });
                for (Index i=0; i<bounds.size(); ++i)
                {
                    const auto& a=bounds[i];
                    for (Index j=i+1; j<bounds.size() && bounds[j].lo.x<=a.hi.x; ++j)
                    {
                        const auto& b=bounds[j];
                        if (a.chain==b.chain || a.hi.y<b.lo.y || b.hi.y<a.lo.y || a.hi.z<b.lo.z || b.hi.z<a.lo.z)
                        { continue; }
                        Separate(points[a.end-1],points[a.end],points[b.end-1],points[b.end],false,settings.friction);
                    }
                }
            }
            for (Index k=0; k<capsules.size(); ++k)
            {
                auto& capsule=capsules[k];
                Point c,d;
                c.bind=c.x=capsule.a; d.bind=d.x=capsule.b; d.radius=capsule.radius;
                c.old=k<lastCapsules.size()?lastCapsules[k].a:c.x;
                d.old=k<lastCapsules.size()?lastCapsules[k].b:d.x;
                const V lo=glm::min(c.x,d.x)-V(d.radius), hi=glm::max(c.x,d.x)+V(d.radius);
                for (const auto& a : bounds)
                {
                    if (!(rig.chains[a.chain].mask & rig.colliders[k].mask) ||
                        glm::any(glm::lessThan(a.hi,lo)) || glm::any(glm::lessThan(hi,a.lo))) { continue; }
                    Separate(points[a.end-1],points[a.end],c,d,true,settings.friction);
                }
                capsule.hit |= d.hit;
            }
        }

        // Reciprocal stretch sweep transmits tension to the root. The forward
        // sweep below enforces exact length in the pre-scale rotation frame.
        void Stretch(const Guide& g)
        {
            for (Index i=g.last; i>g.first; --i)
            {
                auto& a=points[i-1];
                auto& b=points[i];
                const V d=b.x-a.x;
                const float length=glm::length(b.inverse*(a.undo*d)), mass=a.massInv+b.massInv;
                if (length>1.e-7f && mass>0.f)
                {
                    const V correction = d*((1.f-b.length/length)/mass);
                    a.x += a.massInv*correction;
                    b.x -= b.massInv*correction;
                }
            }
        }

        void Anchor(const Guide& g)
        {
            auto& a=points[g.first];
            if (g.ancestor!=None)
            {
                const auto& p=points[g.ancestor];
                a.delta=p.delta;
                a.undo=p.undo;
                a.x=p.x+p.delta*(a.target-p.target);
            }
            else { a.x=a.target; }
        }

        static void Rotate(const Point& a, Point& b, Q q)
        {
            const M local=glm::mat3_cast(q);
            b.delta=a.delta*b.frame*local*b.inverse;
            b.undo=b.frame*glm::transpose(local)*b.inverse*a.undo;
            b.x=a.x+b.delta*(b.target-a.target);
        }

        void Project(const Guide& g, const MotionTuning& tuning, float twist, bool attach, float dt)
        {
            Anchor(g);
            const auto& root=points[g.first];
            const float cosine=std::cos(tuning.limits.x);
            for (Index i=g.first+1; i<=g.last; ++i)
            {
                const auto& a=points[i-1];
                auto& b=points[i];
                if (b.massInv<=0.f)
                {
                    b.swing=Q(1.f,0.f,0.f,0.f);
                    Rotate(a,b,b.swing);
                    continue;
                }
                if (attach)
                {
                    // Separate guide attraction from bending. Transport the
                    // styled chord with the solved parent, not the scalp alone.
                    if (b.followAlpha>0.f)
                    { Attach(b,root.x+root.delta*(b.target-root.target),b.followAlpha,b.followLambda); }
                    Attach(b,a.x+a.delta*(b.target-a.target),b.bendAlpha,b.bendLambda);
                }
                const M inverse=b.inverse*a.undo;
                V dir=Unit(inverse*(b.x-a.x),b.axis);
                const float dot=glm::dot(b.axis,dir);
                if (dot<cosine)
                {
                    dir=cosine*b.axis + std::sin(tuning.limits.x)*Unit(dir-b.axis*dot,Normal(b.axis));
                }
                b.swing=Q(b.axis,dir);
                if (twist>0.f && b.seeded)
                {
                    // Parallel transport last step's material axis. The
                    // residual angle about the new tangent is torsion, not
                    // extra swing. Relax towards the authored roll.
                    const V tangent=Unit(a.delta*(b.frame*dir),b.tangent);
                    const V old=inverse*(Q(b.tangent,tangent)*b.normal);
                    const V now=b.swing*Normal(b.axis);
                    const float roll=std::atan2(glm::dot(dir,glm::cross(now,old)),glm::dot(now,old));
                    const float limit=tuning.limits.x*.5f*twist;
                    const float angle=std::clamp(roll*b.twistMemory,-limit,limit)*b.massInv;
                    b.swing=glm::angleAxis(angle,dir)*b.swing;
                }
                const float cone=HairCone(tuning,glm::distance(b.target,a.target),b.radius);
                b.swing=HairCurvature(b.swing,cone);
                b.swing=HairTurn(b.turn,b.swing,dt,tuning.frequency,cone);
                if (!attach) { b.turn=b.swing; }
                Rotate(a,b,b.swing);
            }
        }

        void Publish(const MotionRig& rig, float h, float scale, float tau, std::vector<BonePose>& offsets,
                     SecondaryMotionDebug* debug)
        {
            for (const auto& g : guides)
            {
                const float weight=rig.chains[g.chain].tuning.weight;
                Anchor(g);
                for (Index i=g.first+1; i<=g.last; ++i)
                {
                    const auto& a=points[i-1];
                    auto& b=points[i];
                    // Keep integrator state at full weight. Only the rendered
                    // FK and the debug lines use the blended parent transform.
                    const V offset=b.x-b.target;
                    const float limit=(.75f+4.f*b.arc)*scale;
                    // Split positional recovery from momentum. A projection
                    // may displace an entire downstream lock. Reuse its new
                    // direction but never inject the full overlap/dt as speed.
                    const float budget=glm::length(b.freeVelocity);
                    b.velocity=ClampLength((offset-b.offset)/h,(std::min)(limit,budget));
                    b.offset=offset;
                    b.tangent=Unit(b.delta*(b.target-a.target),V(0,-1,0));
                    b.normal=Unit(b.delta*(b.frame*Normal(b.axis)),Normal(b.tangent));
                    b.seeded=true;
                    b.meanTurn=b.massInv>0.f ? HairFrame(b.meanTurn,b.swing,h,tau) : Q(1,0,0,0);
                    const Q q=glm::normalize(glm::slerp(Q(1.f,0.f,0.f,0.f),b.meanTurn,weight));
                    offsets[a.joint].rotation=q;
                    Rotate(a,b,q);
                    if (debug) { debug->segments.push_back({a.x,b.x,0.f,b.hit}); }
                }
            }
        }

    public:
        void Step(const MotionRig& rig, const MeshSkinning& skin, const std::vector<glm::mat4>& globals,
                  const glm::mat4& entityToWorld, float dt, glm::vec3 airWorld, const HairSettings& settings,
                  unsigned chainLimit, std::vector<BonePose>& offsets, SecondaryMotionDebug* debug,
                  const HairObstacles* objects=nullptr)
        {
            const auto& bones=skin.skeleton.bones;
            const M world(entityToWorld);
            const float scale=Scale(world);
            const Index count=(std::min)(rig.chains.size(),Index(chainLimit));
            if (globals.size()!=bones.size() || offsets.size()!=bones.size() || !std::isfinite(dt) ||
                !(std::abs(glm::determinant(world))>1.e-12f) || !std::isfinite(scale))
            { points.clear(); return; }
            if (!Finite(airWorld)) { airWorld=V(0.f); }
            const bool reset=dt<=0.f || dt>.1f;
            if (reset) { points.clear(); }
            bundle.Clear();
            guides.clear();
            owner.assign(bones.size(),None);
            Index size=0;
            for (Index k=0; k<count; ++k) { size+=rig.chains[k].joints.size(); }
            points.resize(size);

            Index cursor=0;
            for (Index k=0; k<count; ++k)
            {
                const auto& chain=rig.chains[k];
                const Index first=cursor;
                cursor+=chain.joints.size();
                if (chain.joints.size()<2) { continue; }
                bool valid=true;
                for (Index j=0; j<chain.joints.size(); ++j)
                {
                    const auto id=chain.joints[j];
                    if (id>=bones.size()) { valid=false; break; }
                    if (j+1<chain.joints.size()) { offsets[id].rotation=Q(1.f,0.f,0.f,0.f); }
                    auto& p=points[first+j];
                    const V target(entityToWorld*globals[id][3]);
                    if (!Finite(target)) { valid=false; break; }
                    if (p.joint!=id || glm::distance(target,p.target)>.5f*scale) { p=Point{}; }
                    p.old=p.seeded ? p.x : target;
                    const V speed=p.seeded ? (target-p.target)/dt : V(0.f);
                    const V accelerationStep=HairImpulse(speed,p.filteredSpeed,dt,settings.responseTime);
                    p.target=target;
                    p.joint=id;
                    p.speed=speed;
                    p.bind=skin.referenceGlobals.size()==bones.size() ?
                        V(entityToWorld*skin.referenceGlobals[id][3]) : target;
                    p.delta=p.undo=M(1.f);
                    p.followLambda=p.bendLambda=V(0.f);
                    p.hit=false;
                    if (!j)
                    {
                        p.x=target;
                        p.massInv=p.arc=0.f;
                        p.velocity=V(0.f);
                        p.seeded=true;
                        continue;
                    }
                    auto& a=points[first+j-1];
                    const auto& bone=bones[a.joint];
                    M bind(bone.localBind);
                    if (bone.parent>=0) { bind=M(globals[bone.parent])*bind; }
                    const M global(globals[a.joint]);
                    if (!(std::abs(glm::determinant(bind))>1.e-12f) ||
                        !(std::abs(glm::determinant(global))>1.e-12f))
                    { valid=false; break; }
                    // Joint rotations precede local scale. Leave mirrored
                    // bind frames and nonuniform ancestor scale intact.
                    const M local=glm::inverse(bind)*global;
                    p.frame=world*global;
                    for (int axis=0; axis<3; ++axis) { p.frame[axis]/=glm::length(local[axis]); }
                    p.inverse=glm::inverse(p.frame);
                    const V chord=p.inverse*(p.target-a.target);
                    p.length=glm::length(chord);
                    if (!(p.length>1.e-7f) || !Finite(chord)) { valid=false; break; }
                    p.axis=chord/p.length;
                    p.arc=a.arc+glm::distance(V(globals[id][3]),V(globals[a.joint][3]));
                    const auto paint=j<=chain.segments.size() ? chain.segments[j-1] : HairSegment{};
                    p.massInv=paint.mobility;
                    p.radius=(paint.radius>=0.f ? paint.radius : chain.tuning.limits.y)*scale;
                    if (!reset && p.seeded)
                    {
                        Predict(p,a,paint,chain.tuning,settings,airWorld,accelerationStep,dt,scale);
                        p.old=target-speed*dt+p.offset;
                    }
                    else
                    {
                        p.x=target;
                        p.tangent=Unit(target-a.target,V(0,-1,0));
                        p.normal=Unit(p.frame*Normal(p.axis),Normal(p.tangent));
                        p.seeded=true;
                        if (debug) { debug->segments.push_back({a.target,target,0.f,false}); }
                    }
                }
                if (!valid)
                {
                    for (Index i=first; i<cursor; ++i) { points[i]=Point{}; }
                    continue;
                }
                if (!reset && settings.cohesion>0.f)
                {
                    for (Index i=first+1; i<cursor; ++i)
                    {
                        auto& p=points[i];
                        bundle.Add(p.x,p.old,p.bind,p.tangent,k,glm::distance(p.target,points[i-1].target),
                                   p.radius,p.massInv);
                    }
                }
                for (Index i=first+1; i<cursor; ++i) { owner[points[i-1].joint]=i; }
                guides.push_back({first,cursor-1,k});
            }

            lastCapsules.swap(capsules);
            capsules.clear();
            for (const auto& body : rig.colliders)
            {
                const auto a=entityToWorld*globals[body.a], b=entityToWorld*globals[body.b];
                const float r=body.radius*(std::max)(Scale(M(a)),Scale(M(b)));
                capsules.push_back({V(a*glm::vec4(body.offsetA,1.f)),V(b*glm::vec4(body.offsetB,1.f)),r,false});
            }
            if (!reset && !guides.empty())
            {
                bundle.Solve(dt,settings);
                // LOD order is by chain length, not hierarchy. Resolve forks
                // and gaps between guides through their closest driven bone.
                for (auto& g : guides)
                {
                    for (int j=bones[points[g.first].joint].parent; j>=0; j=bones[j].parent)
                    {
                        if (g.ancestor==None) { g.ancestor=owner[j]; }
                        ++g.depth;
                    }
                }
                std::sort(guides.begin(),guides.end(),[](const Guide& a, const Guide& b) {
                    return a.depth==b.depth ? a.first<b.first : a.depth<b.depth;
                });
                for (int pass=0; pass<5; ++pass)
                {
                    for (const auto& g : guides)
                    {
                        Stretch(g);
                        Project(g,rig.chains[g.chain].tuning,settings.twist,true,dt);
                    }
                    Contacts(rig,settings);
                    if (objects && !objects->Empty())
                    {
                        for (auto& p : points)
                        {
                            if (!(p.massInv>0.f)) { continue; }
                            const auto d=objects->Push(p.old,p.x,p.radius,settings.friction);
                            p.x+=d;
                            p.hit|=glm::dot(d,d)>1.e-16f;
                        }
                    }
                }
                for (const auto& g : guides) { Project(g,rig.chains[g.chain].tuning,settings.twist,false,dt); }
                Publish(rig,dt,scale,settings.responseTime,offsets,debug);
            }
            if (debug) { debug->segments.insert(debug->segments.end(),capsules.begin(),capsules.end()); }
        }
    };
}
