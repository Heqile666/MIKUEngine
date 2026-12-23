// Included in HairRods to share binding, animated target frames, FK, and
// the mapping back to skinned bones. Bullet owns the dynamic state here.
// The joint graph is generated from the asset. No PMX file is required.
struct PmxWorld
{
    using Joint=btGeneric6DofSpring2Constraint;
    using Segment=SecondaryMotionDebug::Segment;
    // Simulate in decimetres so thin capsules stay above Bullet's tolerances.
    static constexpr float Units=10.f;
    static btVector3 To(V p) { return {p.x*Units,p.y*Units,p.z*Units}; }
    static V From(const btVector3& p) { return V(p.x(),p.y(),p.z())/Units; }
    static btTransform Frame(V p,Q q)
    { return btTransform(btQuaternion(q.x,q.y,q.z,q.w),To(p)); }
    static btTransform Obstacle(const Segment& c)
    { return Frame((c.a+c.b)*.5f,Q(V(0,0,1),Unit(c.b-c.a,V(0,0,1)))); }
    static btTransform Target(const Link& e) { return Frame(.5f*(e.root+e.target),e.rest); }
    struct Bone
    {
        btRigidBody* body=nullptr;
        btRigidBody* attachment=nullptr;
        Joint* joint=nullptr;
        V last{}, speed{}, previous{}, predicted{};
        float inertia=1.f;
    };
    const float scale;
    btDefaultCollisionConfiguration config;
    btCollisionDispatcher dispatcher{&config};
    btDbvtBroadphase pairs;
    btSequentialImpulseConstraintSolver solver;
    btDiscreteDynamicsWorld world{&dispatcher,&pairs,&solver,&config};
    std::vector<std::unique_ptr<btCollisionShape>> shapes;
    std::vector<std::unique_ptr<btRigidBody>> bodies;
    std::vector<std::unique_ptr<Joint>> joints;
    std::vector<Bone> bones;
    std::vector<btRigidBody*> obstacles;
    HairBundle bundle;

    ~PmxWorld()
    {
        for (auto& c : joints) { world.removeConstraint(c.get()); }
        for (auto& b : bodies) { world.removeRigidBody(b.get()); }
    }

    btRigidBody* Body(const btTransform& frame,float mass,float radius,float span,
                      int group,int mask,float friction)
    {
        auto& shape=shapes.emplace_back();
        if (!(radius>0)) { shape=std::make_unique<btEmptyShape>(); }
        else { shape=std::make_unique<btCapsuleShapeZ>(Units*radius,Units*span); }
        btVector3 inertia(0,0,0);
        if (mass>0) { shape->calculateLocalInertia(mass,inertia); }
        auto* body=bodies.emplace_back(std::make_unique<btRigidBody>(mass,nullptr,shape.get(),inertia)).get();
        // Initialise the anisotropic inertia in the segment's world frame.
        body->setCenterOfMassTransform(frame);
        body->setInterpolationWorldTransform(frame);
        body->setActivationState(DISABLE_DEACTIVATION);
        body->setFriction(std::sqrt(friction));
        if (!(mass>0)) { body->setCollisionFlags(body->getCollisionFlags()|btCollisionObject::CF_KINEMATIC_OBJECT); }
        world.addRigidBody(body,group,mask);
        return body;
    }

    PmxWorld(const MotionRig& rig,const std::vector<Link>& links,const std::vector<Segment>& caps,
             const HairSettings& settings,float s) : scale(s),bones(links.size())
    {
        world.setGravity(To(V(0,-9.81f*scale*settings.gravityScale,0)));
        world.getSolverInfo().m_numIterations=24;
        world.getSolverInfo().m_splitImpulse=true;
        for (const auto& c : caps)
        {
            auto* b=Body(Obstacle(c),0,c.radius,glm::distance(c.a,c.b),2,1,settings.friction);
            b->setUserIndex(-1-int(obstacles.size()));
            obstacles.push_back(b);
        }
        size_t segment=0;
        for (size_t i=0;i<links.size();++i)
        {
            const auto& e=links[i];
            auto& b=bones[i];
            b.last=(e.root+e.target)*.5f;
            const float mass=e.massInv>0 ? 1.f/(e.massInv*scale) : 0.f;
            const float radius=(std::max)(.0005f*scale,(std::min)(e.radius,e.length*.45f));
            b.body=Body(Target(e),mass,radius,e.length,1,
                        e.radius>0 ? (settings.selfCollision ? 3 : 2) : 0,settings.friction);
            b.body->setUserIndex(int(i));
            if (!e.connected) { segment=0; }
            const auto& chain=rig.chains[e.strand];
            const auto paint=segment<chain.segments.size() ? chain.segments[segment] : HairSegment{};
            ++segment;
            b.inertia=paint.inertia;
            for (size_t k=0;k<caps.size();++k)
            {
                if (!(chain.mask&rig.colliders[k].mask))
                { b.body->setIgnoreCollisionCheck(obstacles[k],true); }
            }
            if (!settings.selfCollision) { continue; }
            // Authored neighbouring ribbons sometimes overlap at rest. They
            // must not explode apart as soon as physics becomes active.
            for (size_t j=0;j<i;++j)
            {
                const auto& f=links[j];
                const auto uv=Closest(e.bindRoot,e.bindTip,f.bindRoot,f.bindTip);
                const V delta=glm::mix(e.bindRoot,e.bindTip,uv.x)-glm::mix(f.bindRoot,f.bindTip,uv.y);
                if (e.parent==j || f.parent==i || Sq(delta)<(e.radius+f.radius)*(e.radius+f.radius))
                { b.body->setIgnoreCollisionCheck(bones[j].body,true); }
            }
        }
        segment=0;
        for (size_t i=0;i<links.size();++i)
        {
            const auto& e=links[i];
            const auto& chain=rig.chains[e.strand];
            if (!e.connected) { segment=0; }
            const auto paint=segment<chain.segments.size() ? chain.segments[segment] : HairSegment{};
            ++segment;
            if (!(e.massInv>0)) { continue; }
            auto& b=bones[i];
            const auto pivot=Frame(e.root,e.rest);
            if (e.parent==None) { b.attachment=Body(pivot,0,0,0,0,0,0); }
            auto* base=b.attachment ? b.attachment : bones[e.parent].body;
            b.joint=joints.emplace_back(std::make_unique<Joint>(*base,*b.body,
                base->getWorldTransform().inverseTimes(pivot),Target(e).inverseTimes(pivot))).get();
            const auto& t=chain.tuning;
            // Lock translations at the common endpoint. The material frame's
            // Z axis follows the lock, so roll is independent of X/Y swing.
            const float cone=HairCone(t,e.length,e.radius);
            const float pin=(1.f-e.mobility)/(std::max)(.05f,e.mobility);
            const float omega=Tau*t.frequency;
            const auto inv=b.body->getInvInertiaDiagLocal();
            for (int axis=0;axis<3;++axis)
            {
                const float limit=axis==2 ? cone*(1.f-.85f*settings.twist) : cone;
                b.joint->setLimit(axis,0.f,0.f);
                b.joint->setLimit(axis+3,-limit,limit);
                const float factor=axis==2 ? .5f+4.f*settings.twist : .45f+5.f*paint.bending*paint.bending;
                const float frequency=omega*(factor+pin);
                const float moment=1.f/inv[axis];
                b.joint->enableSpring(axis+3,true);
                b.joint->setStiffness(axis+3,moment*frequency*frequency);
                b.joint->setDamping(axis+3,2.f*t.damping*moment*frequency);
                b.joint->setEquilibriumPoint(axis+3,0.f);
            }
            world.addConstraint(b.joint,false);
        }
    }

    void Step(const MotionRig& rig,std::vector<Link>& links,std::vector<Segment>& caps,
              V air,const HairSettings& settings,float dt,const HairObstacles* scene)
    {
        bundle.Clear();
        for (size_t k=0;k<caps.size();++k) { obstacles[k]->setWorldTransform(Obstacle(caps[k])); }
        for (size_t i=0;i<links.size();++i)
        {
            const auto& e=links[i];
            auto& b=bones[i];
            if (!b.joint) { b.body->setWorldTransform(Target(e)); continue; }
            const auto pivot=Frame(e.root,e.rest);
            if (b.attachment) { b.attachment->setWorldTransform(pivot); }
            // In Blend, the local rest curvature follows the animated pose.
            const auto parent=b.attachment ? pivot : Target(links[e.parent]);
            b.joint->setFrames(parent.inverseTimes(pivot),Target(e).inverseTimes(pivot));
            const auto& t=rig.chains[e.strand].tuning;
            const V target=(e.root+e.target)*.5f;
            const V dv=HairImpulse((target-b.last)/dt,b.speed,dt,settings.responseTime);
            b.last=target;
            b.previous=From(b.body->getCenterOfMassPosition());
            V v=From(b.body->getLinearVelocity());
            // The moving anchor already supplies full inertia. Add only the
            // requested difference, measured relative to the body's target.
            v+=(1.f-t.gain*b.inertia)*Limit(dv,80.f*scale*dt);
            const V axis=From(b.body->getWorldTransform().getBasis().getColumn(2))*Units;
            const V wind=air-v;
            const V cross=wind-axis*glm::dot(axis,wind);
            const float drag=HairDrag(dt,scale,settings)*glm::length(cross);
            v+=cross*(drag/(1.f+drag));
            const float omega=Tau*t.frequency;
            const float k=omega*omega*settings.shapeMemory;
            v+=k*dt*(target-b.previous)/(1.f+k*dt*dt);
            v=b.speed+(v-b.speed)*std::exp(-t.damping*omega*dt);
            b.predicted=b.previous+dt*v;
            bundle.Add(b.predicted,b.previous,(e.bindRoot+e.bindTip)*.5f,axis,
                       e.strand,e.length,e.radius,e.massInv);
        }
        bundle.Solve(dt,settings);
        for (size_t i=0;i<bones.size();++i)
        {
            auto& b=bones[i];
            if (!b.joint) { continue; }
            if (scene)
            {
                const V d=scene->Push(b.previous,b.predicted,links[i].radius,settings.friction);
                b.predicted+=Limit(d,.25f*links[i].length);
                links[i].hit=Sq(d)>1.e-16f;
            }
            b.body->setLinearVelocity(To((b.predicted-b.previous)/dt));
        }
        world.stepSimulation(dt,0);
        for (size_t i=0;i<links.size();++i)
        {
            auto& e=links[i];
            const auto& m=bones[i].body->getWorldTransform();
            const auto q=m.getRotation();
            e.q=Rotation(Q(q.w(),q.x(),q.y(),q.z()));
        }
        for (int i=0;i<dispatcher.getNumManifolds();++i)
        {
            const auto* pair=dispatcher.getManifoldByIndexInternal(i);
            if (!pair->getNumContacts()) { continue; }
            for (auto id : {pair->getBody0()->getUserIndex(),pair->getBody1()->getUserIndex()})
            {
                if (id>=0 && size_t(id)<links.size()) { links[size_t(id)].hit=true; }
                else if (id<0 && size_t(-1-id)<caps.size()) { caps[size_t(-1-id)].hit=true; }
            }
        }
    }
};
