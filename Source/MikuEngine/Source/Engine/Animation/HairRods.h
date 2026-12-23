#pragma once
#include "SecondaryMotion.h"
#include "MeshSkinning.h"
#include "HairDynamics.h"
#include "HairObstacles.h"
#include <btBulletDynamicsCommon.h>
#include <BulletDynamics/ConstraintSolver/btGeneric6DofSpring2Constraint.h>
#include <memory>
#include <algorithm>
#include <array>
#include <cmath>
#include <numeric>

namespace MIKU
{
    // XPBD on discrete Cosserat rods for live guides and the fixed-rate bake.
    // Each link carries a material frame and a centreline endpoint. Animated frames supply
    // the intrinsic curvature and roll of styled guides at this sample.
    class HairRods
    {
        using V = glm::vec3;
        using M = glm::mat3;
        using Q = glm::quat;
        using Id = std::uint32_t;
        static constexpr Id None = UINT32_MAX;
        static constexpr float Tau = 6.28318530718f;

        static float Sq(V v) { return glm::dot(v,v); }
        static bool Finite(V v) { return std::isfinite(Sq(v)); }
        static V Unit(V v, V fallback)
        {
            const float d = Sq(v);
            return d > 1.e-16f && std::isfinite(d) ? v / std::sqrt(d) : fallback;
        }
        static V Limit(V v, float maxLength)
        {
            const float d = Sq(v);
            if (!std::isfinite(d)) { return V(0); }
            return d > maxLength*maxLength ? v * (maxLength/std::sqrt(d)) : v;
        }
        static V Normal(V tangent, V hint)
        {
            const V n = hint - tangent*glm::dot(tangent,hint);
            if (Sq(n)>1.e-10f) { return glm::normalize(n); }
            return glm::normalize(glm::cross(tangent,std::abs(tangent.y)<.8f ? V(0,1,0) : V(1,0,0)));
        }
        static float Scale(const M& frame)
        { return std::sqrt((std::max)({Sq(frame[0]),Sq(frame[1]),Sq(frame[2])})); }
        static Q Identity() { return Q(1.f,0.f,0.f,0.f); }
        static Q Rotation(Q q)
        {
            const float d = glm::dot(q,q);
            if (!std::isfinite(d) || d<1.e-12f) { return Identity(); }
            return q * ((q.w<0.f ? -1.f : 1.f)/std::sqrt(d));
        }
        static Q Directors(V tangent, V hint)
        {
            const V n = Normal(tangent,hint);
            return Rotation(glm::quat_cast(M(n,glm::cross(tangent,n),tangent)));
        }
        // Rotation increments are expressed in world-space radians. Use the
        // near-identity series for the small corrections inside the solver.
        static Q Exp(V v)
        {
            const float d = Sq(v);
            if (d < 1.e-6f) { return Q(1.f-.125f*d, v*.5f); }
            const float angle = std::sqrt(d);
            return Q(std::cos(.5f*angle),v*(std::sin(.5f*angle)/angle));
        }
        static V Log(Q q)
        {
            q = Rotation(q);
            const V v(q.x,q.y,q.z);
            const float s = glm::length(v);
            return v * (s<.0005f ? 2.f : 2.f*std::atan2(s,q.w)/s);
        }

        struct Link
        {
            Id joint = None, child = None, parent = None, strand = None, depth = 0;
            bool connected = false, hit = false;
            // World-space particle and frame history. Velocities are relative
            // to the authored guide, so constant-speed travel adds no impulse.
            V x{}, old{}, velocity{}, target{}, targetSpeed{};
            V filteredSpeed{0.f}, filteredSpin{0.f}, oldRoot{0.f};
            Q q = Identity(), previous = Identity(), rest = Identity();
            Q turn = Identity(), meanTurn = Identity();
            V spin{}, targetSpin{}, normalHint{};
            V root{}, tangent{}, lambda{}, bindRoot{}, bindTip{};
            float length = 0, radius = 0, mobility = 0, massInv = 0, inertiaInv = 0;
            float bendAlpha = 0, twistAlpha = 0, maxSpeed = 0;
            M bone{1.f};
            V localAxis{}, localNormal{};
            // Exact affine maps from animated to solved and blended FK.
            M solved{1.f}, displayed{1.f};
            V shift{0.f}, displayShift{0.f};
        };
        struct Bounds { V lo, hi; Id id; };

        std::vector<Link> links;
        std::vector<Id> order, owner;
        std::vector<Bounds> bounds, capsuleBounds;
        std::vector<SecondaryMotionDebug::Segment> capsules, lastCapsules;
        HairBundle bundle;
        const HairObstacles* scene=nullptr;
        #include "HairSheets.inl"

        // The binding orders chains by visibility, not hierarchy. Follow the
        // nearest controlled ancestor even across gaps of unanimated joints.
        bool Topology(const MotionRig& rig, const MeshSkinning& skin, Id chains)
        {
            const auto& bones = skin.skeleton.bones;
            links.clear();
            owner.assign(bones.size(),None);
            for (Id c=0; c<chains; ++c)
            {
                const auto& chain = rig.chains[c];
                for (size_t j=1; j<chain.joints.size(); ++j)
                {
                    const Id a=chain.joints[j-1], b=chain.joints[j];
                    if (a>=bones.size() || b>=bones.size() || owner[a]!=None ||
                        bones[b].parent!=int(a)) { return false; }
                    owner[a]=Id(links.size());
                    auto& e=links.emplace_back();
                    e.joint=a; e.child=b; e.strand=c;
                    // The fork inherits its real pivot but the virtual end
                    // must not apply a second length constraint to its parent.
                    e.connected=j>1 && !(j+1==chain.joints.size() && chain.HasVirtualTip());
                    e.mobility=j<=chain.segments.size() ? chain.segments[j-1].mobility : 1.f;
                }
            }
            for (auto& e : links)
            {
                int p=bones[e.joint].parent;
                while (p>=0)
                {
                    if (size_t(p)>=bones.size() || ++e.depth>bones.size()) { return false; }
                    if (e.parent==None) { e.parent=owner[p]; }
                    p=bones[p].parent;
                }
            }
            order.resize(links.size());
            std::iota(order.begin(),order.end(),Id(0));
            std::stable_sort(order.begin(),order.end(),[&](Id a,Id b){return links[a].depth<links[b].depth;});
            bounds.resize(links.size());
            return true;
        }

        bool Predict(const MeshSkinning& skin, const std::vector<glm::mat4>& globals, const glm::mat4& world,
                     const MotionRig& rig, float scale, float dt, V air, const HairSettings& settings, bool seed)
        {
            const HairSegment defaults;
            bundle.Clear();
            if (!seed && !pmx) { for (auto& e : links) { e.oldRoot=Root(e); } }
            const bool hybrid=settings.solver==HairSolver::Hybrid;
            Id strand=None;
            size_t index=0;
            float arc=0.f;
            for (auto& e : links)
            {
                if (strand!=e.strand) { strand=e.strand; index=0; arc=0.f; }
                const auto& chain=rig.chains[strand];
                const auto& tune=chain.tuning;
                const auto& paint=index<chain.segments.size() ? chain.segments[index] : defaults;
                ++index;
                const auto& joint=skin.skeleton.bones[e.joint];
                auto base=world*globals[e.joint];
                V target(world*globals[e.child][3]);
                e.root=V(base[3]);
                if (seed)
                {
                    const auto& reference=skin.referenceGlobals.size()==globals.size() ? skin.referenceGlobals : globals;
                    e.bindRoot=V(world*reference[e.joint][3]);
                    e.bindTip=V(world*reference[e.child][3]);
                }
                e.length=glm::distance(target,e.root);
                if (!Finite(target) || !Finite(e.root) || !(e.length>1.e-7f)) { return false; }
                e.tangent=(target-e.root)/e.length;
                // Rotation precedes local scale in BonePose. Remove only the
                // animated local scale, retaining mirrored and scaled ancestors.
                M bind(joint.localBind);
                if (joint.parent>=0) { bind=M(globals[joint.parent])*bind; }
                if (!(std::abs(glm::determinant(bind))>1.e-12f)) { return false; }
                const M relative=glm::inverse(bind)*M(globals[e.joint]);
                e.bone=M(base);
                for (int k=0; k<3; ++k)
                {
                    const float s=glm::length(relative[k]);
                    if (!(s>1.e-8f)) { return false; }
                    e.bone[k]/=s;
                }
                if (!(std::abs(glm::determinant(e.bone))>1.e-12f)) { return false; }
                e.localAxis=Unit(glm::inverse(e.bone)*e.tangent,V(0,0,1));
                if (seed) { e.normalHint=Normal(e.localAxis,V(0)); }
                e.localNormal=Normal(e.localAxis,e.normalHint);
                const Q rest=Directors(e.tangent,e.bone*e.localNormal);
                e.radius=(paint.radius<0.f ? tune.limits.y : paint.radius)*scale;
                e.hit=false;
                e.mobility=tune.enabled && tune.weight>0.f && tune.mode!=MotionMode::Animation ?
                    std::clamp(paint.mobility,0.f,1.f) : 0.f;
                const float len=(std::max)(e.length,scale*1.e-4f);
                e.massInv=e.mobility/len;
                // Unit line density. A segment's transverse moment is m*L^2/12.
                e.inertiaInv=12.f*e.massInv/(len*len);
                arc+=len;
                e.maxSpeed=2.f*scale+5.f*arc;
                e.lambda=V(0);
                if (settings.solver==HairSolver::Pmx)
                {
                    e.rest=rest;
                    e.target=target;
                    continue;
                }
                if (hybrid && !seed)
                {
                    PredictGuide(e,rest,target,tune,paint,dt,scale,air,settings);
                    continue;
                }
                if (seed || e.mobility==0.f)
                {
                    e.x=e.old=e.target=target;
                    e.rest=e.q=e.previous=rest;
                    e.velocity=e.targetSpeed=e.spin=e.targetSpin=V(0);
                    e.filteredSpeed=e.filteredSpin=V(0);
                    continue;
                }

                const float omega=Tau*tune.frequency;
                // Cantilever fundamental frequency scales with inverse length
                // squared. Compensate discretisation on long multi-link guides.
                const float spans=float(chain.joints.size()-1);
                const float factor=std::clamp(spans*spans/3.516f,1.f,12.f);
                const float bend=omega*dt*factor*(.25f+3.f*paint.bending*paint.bending);
                const float twist=omega*dt*(.5f+5.f*settings.twist);
                e.bendAlpha=e.inertiaInv/(std::max)(12.f*bend*bend,1.e-9f);
                e.twistAlpha=e.inertiaInv/(std::max)(twist*twist,1.e-9f);

                const float inertia=tune.gain*paint.inertia;
                const float decay=std::exp(-2.f*tune.damping*omega*dt);
                const V speed=(target-e.target)/dt;
                const V spin=Log(rest*glm::conjugate(e.rest))/dt;
                const V impulse=Limit(HairImpulse(speed,e.filteredSpeed,dt,settings.responseTime),scale*90.f*dt);
                V v=decay*(e.velocity-inertia*impulse);
                const V flow=air-(v+e.filteredSpeed);
                const V axial=e.tangent*glm::dot(flow,e.tangent);
                const V crossFlow=flow-axial;
                const float load=HairDrag(dt,scale,settings);
                // Bounded quadratic cylinder drag, weaker along the fibre.
                const float drag=load*glm::length(crossFlow);
                const float friction=.12f*load*glm::length(axial);
                v+=crossFlow*(drag/(1.f+drag))+axial*(friction/(1.f+friction));
                v.y-=9.81f*settings.gravityScale*scale*dt;
                const float fixed=1.f-e.mobility;
                const float lock=e.mobility/(e.mobility+fixed*fixed*omega*dt);
                e.old=e.x;
                e.previous=e.q;
                // Weak, implicit global shape memory is independent of the
                // rod's intrinsic curvature. It vanishes at a free setting.
                const float k=omega*omega*settings.shapeMemory/(1.f+3.f*arc/scale);
                e.x=target+lock*(e.x-e.target+dt*Limit(v,e.maxSpeed))/(1.f+k*dt*dt);
                const V angularImpulse=HairImpulse(spin,e.filteredSpin,dt,settings.responseTime);
                const V angular=spin+decay*(e.spin-inertia*Limit(angularImpulse,600.f*dt));
                e.q=Rotation(Exp(dt*Limit(angular,100.f))*e.q);
                e.target=target; e.targetSpeed=speed;
                e.rest=rest; e.targetSpin=spin;
                if (settings.cohesion>0.f)
                { bundle.Add(e.x,e.old,e.bindTip,e.tangent,e.strand,e.length,e.radius,e.massInv); }
            }
            if (!seed) { bundle.Solve(dt,settings); }
            return true;
        }

        V Root(const Link& e) const
        {
            if (e.parent==None) { return e.root; }
            const auto& p=links[e.parent];
            return e.connected ? p.x : p.x+(p.q*glm::conjugate(p.rest))*(e.root-p.target);
        }

        // XPBD on the difference of adjacent material frames. Relative to
        // their animated rest rotation, the two transverse modes describe
        // bending and the axial component describes torsion.
        void Bend(Link& e)
        {
            if (e.massInv==0.f) { return; }
            const Q parent=e.parent==None ? Identity() :
                links[e.parent].q*glm::conjugate(links[e.parent].rest);
            const Q goal=parent*e.rest;
            const V strain=Log(e.q*glm::conjugate(goal));
            const V direction=e.q*V(0,0,1);
            const V axis=Unit(direction+goal*V(0,0,1),direction);
            const float other=e.connected ? links[e.parent].inertiaInv : 0.f;
            const float weight=e.inertiaInv+other;
            const V twist=axis*glm::dot(axis,strain);
            const V lambdaT=axis*glm::dot(axis,e.lambda);
            const V impulse=-(strain-twist+e.bendAlpha*(e.lambda-lambdaT))/(weight+e.bendAlpha)
                            -(twist+e.twistAlpha*lambdaT)/(weight+e.twistAlpha);
            e.lambda+=impulse;
            e.q=Rotation(Exp(e.inertiaInv*impulse)*e.q);
            if (other>0.f)
            {
                auto& p=links[e.parent];
                p.q=Rotation(Exp(-other*impulse)*p.q);
            }
        }

        // Unshearable, inextensible centreline. Solve the three components
        // of x1-x0-L*d3=0 including the rotation gradient of d3.
        void Align(Link& e)
        {
            if (e.massInv==0.f) { return; }
            const V director=e.q*V(0,0,1);
            const V strain=e.x-Root(e)-e.length*director;
            const float other=e.connected ? links[e.parent].massInv : 0.f;
            const float weight=other+e.massInv;
            const V longitudinal=director*glm::dot(director,strain);
            const V impulse=-longitudinal/weight-(strain-longitudinal)/(weight+e.inertiaInv*e.length*e.length);
            e.x+=e.massInv*impulse;
            if (other>0.f) { links[e.parent].x-=other*impulse; }
            const V torque=-e.length*e.inertiaInv*glm::cross(director,impulse);
            e.q=Rotation(Exp(torque)*e.q);
        }

        static glm::vec2 Closest(V a, V b, V c, V d)
        {
            const V u=b-a, v=d-c, w=a-c;
            const float uu=Sq(u), vv=Sq(v), uv=glm::dot(u,v);
            const float uw=glm::dot(u,w), vw=glm::dot(v,w);
            const float det=uu*vv-uv*uv;
            float s=det>1.e-6f*uu*vv ? std::clamp((uv*vw-vv*uw)/det,0.f,1.f) : .5f;
            const float t=vv>1.e-14f ? std::clamp((vw+s*uv)/vv,0.f,1.f) : 0.f;
            s=uu>1.e-14f ? std::clamp((t*uv-uw)/uu,0.f,1.f) : 1.f;
            return {s,t};
        }
        float InverseMass(const Link& e, float t) const
        {
            const float base=e.connected ? links[e.parent].massInv : 0.f;
            return base*(1.f-t)*(1.f-t)+e.massInv*t*t;
        }
        void Move(Link& e, V correction, float t)
        {
            // An impact very close to a pin has almost no leverage. Bound
            // the step so this cannot throw the free endpoint across a limb.
            e.x+=Limit((e.massInv*t)*correction,.3f*e.length);
            if (e.connected)
            {
                auto& p=links[e.parent];
                p.x+=Limit((p.massInv*(1.f-t))*correction,.3f*p.length);
            }
            e.hit=true;
        }
        bool Contact(Link& e, Link* other, V c, V d, V oldC, V oldD, float radius, float friction, bool tipOnly=false)
        {
            const V a=Root(e), b=e.x;
            const glm::vec2 uv=Closest(tipOnly ? b : a,b,c,d);
            const V separation=glm::mix(a,b,uv.x)-glm::mix(c,d,uv.y);
            const float d2=Sq(separation);
            if (d2>=radius*radius) { return false; }
            const float w=InverseMass(e,uv.x)+(other ? InverseMass(*other,uv.y) : 0.f);
            if (!(w>1.e-10f)) { return false; }
            const float length=std::sqrt(d2);
            if (other)
            {
                // Do not blow apart a fringe whose guides share a root or
                // are already spaced more closely than their painted radii.
                const V u=glm::mix(e.bindRoot,e.bindTip,uv.x);
                const V v=glm::mix(other->bindRoot,other->bindTip,uv.y);
                radius=(std::min)(radius,glm::distance(u,v));
                if (length>=radius) { return false; }
            }
            V n;
            if (length>1.e-7f) { n=separation/length; }
            else
            {
                // At a centreline crossing prefer the pre-impact side.
                const V hint=other ? e.old-other->old : e.old-c;
                n=Unit(glm::cross(b-a,d-c),Normal(e.tangent,hint));
                if (glm::dot(n,hint)<0.f) { n=-n; }
            }
            const V travel=separation-(glm::mix(e.oldRoot,e.old,uv.x)-glm::mix(oldC,oldD,uv.y));
            const V correction=HairContactStep(n,radius-length,travel,friction)/w;
            Move(e,correction,uv.x);
            if (other) { Move(*other,-correction,uv.y); }
            return true;
        }
        void Contacts(const MotionRig& rig, const HairSettings& settings)
        {
            if (settings.selfCollision)
            {
                for (Id i=0; i<links.size(); ++i)
                {
                    const auto& e=links[i];
                    const V a=Root(e);
                    bounds[i]={glm::min(a,e.x)-V(e.radius),glm::max(a,e.x)+V(e.radius),i};
                }
                std::sort(bounds.begin(),bounds.end(),[](const auto& a,const auto& b) {
                    return a.lo.x==b.lo.x ? a.id<b.id : a.lo.x<b.lo.x;
                });
                for (size_t i=0; i<bounds.size(); ++i)
                {
                    const auto& a=bounds[i];
                    auto& u=links[a.id];
                    for (size_t j=i+1; j<bounds.size(); ++j)
                    {
                        const auto& b=bounds[j];
                        if (b.lo.x>a.hi.x) { break; }
                        if (b.lo.y>a.hi.y || a.lo.y>b.hi.y || b.lo.z>a.hi.z || a.lo.z>b.hi.z) { continue; }
                        auto& v=links[b.id];
                        if (u.parent==b.id || v.parent==a.id || u.child==v.joint || v.child==u.joint) { continue; }
                        Contact(u,&v,Root(v),v.x,v.oldRoot,v.old,u.radius+v.radius,settings.friction);
                    }
                }
            }
            for (auto& e : links)
            {
                // Conservative broad phase for the two narrow-phase tests.
                // The span can move at either end after any accepted contact.
                const auto spanBox=[&]() {
                    const V a=Root(e);
                    return Bounds{glm::min(a,e.x)-V(e.radius),glm::max(a,e.x)+V(e.radius),0};
                };
                Bounds span=spanBox();
                for (size_t k=0; k<capsules.size(); ++k)
                {
                    const auto& box=capsuleBounds[k];
                    if (span.hi.y<box.lo.y || span.lo.y>box.hi.y ||
                        span.hi.z<box.lo.z || span.lo.z>box.hi.z ||
                        span.hi.x<box.lo.x || span.lo.x>box.hi.x) { continue; }
                    if (!(rig.chains[e.strand].mask&rig.colliders[k].mask)) { continue; }
                    auto& capsule=capsules[k];
                    const float gap=capsule.radius+e.radius;
                    // Closest span contact can be at an immovable root.
                    // Also test the free endpoint against the same capsule.
                    const auto& prev=k<lastCapsules.size() ? lastCapsules[k] : capsule;
                    bool hit=e.massInv>0.f && Contact(e,nullptr,capsule.a,capsule.b,prev.a,prev.b,gap,settings.friction,true);
                    hit|=Contact(e,nullptr,capsule.a,capsule.b,prev.a,prev.b,gap,settings.friction);
                    if (hit) { capsule.hit=true; span=spanBox(); }
                }
                if (!scene || !(e.massInv>0.f)) { continue; }
                // A prop can pass between joints without touching an endpoint.
                for (float t : {.5f,1.f})
                {
                    const V d=scene->Push(glm::mix(e.oldRoot,e.old,t),glm::mix(Root(e),e.x,t),
                                          e.radius,settings.friction);
                    if (Sq(d)>1.e-16f) { Move(e,d/InverseMass(e,t),t); }
                }
            }
        }

        #include "HairPmx.inl"
        std::unique_ptr<PmxWorld> pmx;

        // Enforce exact local length in the pre-scale bone frame. Simulate
        // the unblended guide to avoid feeding the display blend back into
        // the physical state. Emit offsets in the rig's post-rotation order.
        bool Finish(Link& e, float dt, float tau, const MotionTuning& tune, BonePose& output)
        {
            const auto* parent=e.parent==None ? nullptr : &links[e.parent];
            const M before=parent ? parent->solved : M(1.f);
            const M display=parent ? parent->displayed : M(1.f);
            const V root=before*e.root+(parent ? parent->shift : V(0));
            const V displayRoot=display*e.root+(parent ? parent->displayShift : V(0));
            const M frame=before*e.bone;
            if (!(std::abs(glm::determinant(frame))>1.e-12f)) { return false; }
            const M inverse=glm::inverse(frame);
            Q turn=Identity();
            if (e.massInv>0.f)
            {
                const V axis=e.localAxis;
                // A rigid body supplies its own material frame. Keep joint
                // separation errors out of the orientation of child links.
                const Q orientation=hybrid_ ? stations[size_t(&e-links.data())].material : e.q;
                const V to=Unit(inverse*((pmx || hybrid_) ? orientation*V(0,0,e.length) : e.x-root),axis);
                const float angle=hybrid_ ? RelaxCone(tune.limits.x) : tune.limits.x;
                const float cosine=std::cos(angle);
                const V goal=glm::dot(axis,to)>=cosine ? to :
                    axis*cosine+Normal(axis,to)*std::sin(angle);
                const Q swing=Rotation(Q(axis,goal));
                const V across=swing*e.localNormal;
                const V material=Normal(goal,inverse*(orientation*V(1,0,0)));
                const float roll=std::atan2(glm::dot(goal,glm::cross(across,material)),glm::dot(across,material));
                const float twist=hybrid_ ? roll*twistCarry_ : roll;
                turn=Rotation(Exp(goal*std::clamp(twist,-angle,angle))*swing);
                const float cone=hybrid_ ? GuideCone(e,tune) : HairCone(tune,e.length,e.radius);
                turn=hybrid_ ? HairCurvature(turn,cone) :
                    HairTurn(e.turn,HairCurvature(turn,cone),dt,tune.frequency,cone);
            }
            e.turn=turn;

            const M inverseBone=glm::inverse(e.bone);
            e.solved=frame*glm::mat3_cast(turn)*inverseBone;
            e.shift=root-e.solved*e.root;
            if (!hybrid_) { e.x=root+e.solved*(e.target-e.root); }
            const V direction=Unit(e.x-root,e.tangent);
            if (!hybrid_) { e.q=Directors(direction,frame*(turn*e.localNormal)); }
            if (!Finite(e.x)) { return false; }
            if (!hybrid_ && !pmx)
            {
                e.velocity=Limit((e.x-e.old)/dt-e.targetSpeed,e.maxSpeed);
                // Do not reinterpret depenetration as an external twisting torque.
                const float angularSpeed=Tau*tune.frequency*tune.limits.x;
                e.spin=Limit(Log(e.q*glm::conjugate(e.previous))/dt-e.targetSpin,angularSpeed);
            }

            e.meanTurn=e.massInv>0.f ? HairFrame(e.meanTurn,turn,dt,hybrid_ ? 0.f : tau) : Identity();
            const Q applied=Rotation(glm::slerp(Identity(),e.meanTurn,tune.weight));
            output.rotation=applied;
            e.displayed=display*e.bone*glm::mat3_cast(applied)*inverseBone;
            e.displayShift=displayRoot-e.displayed*e.root;
            return true;
        }

    public:
        // Offsets for unrelated groups are left untouched. A zero time step
        // reseeds both position and angular history including attachment roll.
        void Step(const MotionRig& rig, const MeshSkinning& skin, const std::vector<glm::mat4>& globals,
                  const glm::mat4& entityToWorld, float dt, glm::vec3 airWorld, const HairSettings& settings,
                  unsigned chainLimit, std::vector<BonePose>& offsets, SecondaryMotionDebug* debug,
                  const HairObstacles* objects=nullptr)
        {
            scene=objects && !objects->Empty() ? objects : nullptr;
            const Id chains=(std::min)(chainLimit,Id(rig.chains.size()));
            const auto reset=[&]() {
                for (const auto& e : links)
                { if (e.joint<offsets.size()) { offsets[e.joint].rotation=Identity(); } }
                links.clear();
            };
            if (debug) { debug->segments.clear(); }
            const M world(entityToWorld);
            const float scale=Scale(world);
            if (skin.skeleton.bones.size()!=globals.size() || offsets.size()!=globals.size() ||
                !std::isfinite(dt) || dt<0.f || !Finite(airWorld) || !ValidHairSettings(settings) ||
                !std::isfinite(scale) || !(std::abs(glm::determinant(world))>1.e-12f))
            { reset(); return; }
            size_t count=0;
            const bool rigid=settings.solver==HairSolver::Pmx;
            const bool hybrid=settings.solver==HairSolver::Hybrid;
            bool seed=dt==0.f || links.empty() || owner.size()!=globals.size() ||
                      rigid!=bool(pmx) || hybrid!=hybrid_ || (pmx && std::abs(pmx->scale-scale)>scale*.001f);
            for (Id c=0; c<chains; ++c)
            {
                const auto& joints=rig.chains[c].joints;
                for (size_t j=1; j<joints.size(); ++j,++count)
                {
                    if (count>=links.size() || links[count].joint!=joints[j-1] ||
                        links[count].child!=joints[j] || links[count].strand!=c) { seed=true; }
                }
            }
            if (count!=links.size()) { seed=true; }
            if (seed)
            {
                reset();
                pmx.reset();
                hybrid_=hybrid;
                if (!Topology(rig,skin,chains)) { reset(); return; }
            }
            if (!Predict(skin,globals,entityToWorld,rig,scale,dt,airWorld,settings,seed))
            { reset(); return; }

            lastCapsules.swap(capsules);
            capsules.clear();
            capsuleBounds.clear();
            for (const auto& collider : rig.colliders)
            {
                if (collider.a>=globals.size() || collider.b>=globals.size()) { reset(); return; }
                const auto a=entityToWorld*globals[collider.a], b=entityToWorld*globals[collider.b];
                const float radius=collider.radius*(std::max)(Scale(M(a)),Scale(M(b)));
                capsules.push_back({V(a*glm::vec4(collider.offsetA,1.f)),V(b*glm::vec4(collider.offsetB,1.f)),radius,false});
                const auto& cap=capsules.back();
                capsuleBounds.push_back({glm::min(cap.a,cap.b)-V(radius),glm::max(cap.a,cap.b)+V(radius),0});
            }
            if (seed)
            {
                if (rigid) { pmx=std::make_unique<PmxWorld>(rig,links,capsules,settings,scale); }
                if (hybrid) { BuildSheets(rig); }
                for (Id i=0;i<links.size();++i)
                { offsets[links[i].joint].rotation=Identity(); }
            }
            else
            {
                if (pmx) { pmx->Step(rig,links,capsules,airWorld,settings,dt,scene); }
                else if (hybrid) { SolveGuides(rig,settings,dt); }
                else
                {
                    // Alternate directions to transmit impulses both ways.
                    for (int sweep=0; sweep<8; ++sweep)
                    {
                        for (size_t j=0; j<order.size(); ++j)
                        {
                            auto& e=links[order[(sweep&1) ? order.size()-1-j : j]];
                            Bend(e);
                            Align(e);
                        }
                        Contacts(rig,settings);
                    }
                }
                for (auto id : order)
                {
                    auto& e=links[id];
                    if (!Finish(e,dt,settings.responseTime,rig.chains[e.strand].tuning,offsets[e.joint])) { reset(); return; }
                }
            }
            if (debug)
            {
                for (const auto& e : links)
                {
                    debug->segments.push_back({e.displayed*e.root+e.displayShift,
                                               e.displayed*e.target+e.displayShift,0.f,e.hit});
                }
                debug->segments.insert(debug->segments.end(),capsules.begin(),capsules.end());
            }
        }
    };
}
