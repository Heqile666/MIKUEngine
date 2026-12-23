// Included by HairRods. The live sheet solver shares binding, masks,
// moving capsule contacts, and the final FK pass with the other modes.
// Free nodes integrate world momentum around the current rest curvature.
struct Station
{
    float depth=0.f, spans=0.f, bend=0.f, reach=0.f, lever=1.f;
    Id first=None;
    V freeSpeed{0.f}, drive{0.f}, support{0.f};
    V wake{0.f}, angularVelocity{0.f}, acceleration{0.f};
    Q filtered=Identity(), material=Identity();
};
struct Seam
{
    Id a,b;
    float width, strength;
};
std::vector<Station> stations;
std::vector<Seam> seams;
bool hybrid_=false;
float twistCarry_=0.f, constraintScale_=1.f;

void BuildSheets(const MotionRig& rig)
{
    stations.assign(links.size(),Station{});
    seams.clear();
    // A fork may be represented by a very short virtual bone. Measure the
    // supported arc, including the offset to each child lock. Do this after
    // topology selection so inactive guides cannot load a live attachment.
    for (auto it=order.rbegin();it!=order.rend();++it)
    {
        const auto& e=links[*it];
        auto& s=stations[*it];
        s.reach=(std::max)(s.reach,e.length);
        if (e.parent!=None)
        {
            auto& upstream=stations[e.parent];
            upstream.reach=(std::max)(upstream.reach,s.reach+glm::distance(e.root,links[e.parent].root));
        }
    }
    for (Id i=0;i<links.size();)
    {
        const Id begin=i;
        float length=0.f;
        do
        {
            const auto& e=links[i];
            auto& s=stations[i];
            s.first=begin;
            s.support=e.root;
            s.filtered=s.material=e.rest;
            s.depth=length+.5f*e.length;
            length+=e.length;
            ++i;
        } while (i<links.size() && links[i].connected);
        auto& hinge=stations[begin];
        if (hinge.reach>length*1.001f) { hinge.lever=length/hinge.reach; }
        for (Id j=begin;j<i;++j)
        {
            auto& s=stations[j];
            s.depth/=length;
            s.spans=float(i-begin);
        }
    }

    // Neighbours are material, not spatial. An arm sweeping two locks past
    // one another must never create a new seam. Allow at most one match per
    // neighbouring lock and require mutual choices on both sides.
    struct Nearest { Id id=None; float cost=1.e9f; };
    std::vector<std::array<Nearest,2>> adjacent(links.size());
    std::vector<Nearest> closest(rig.chains.size());
    const auto midpoint=[](const Link& e){ return (e.bindRoot+e.bindTip)*.5f; };
    const auto axis=[](const Link& e){ return Unit(e.bindTip-e.bindRoot,e.tangent); };
    for (Id i=0;i<links.size();++i)
    {
        // The virtual arm of a shared pivot represents all its daughters.
        // Joining it to a ribbon would couple the pivot to itself.
        if (stations[i].lever<1.f) { continue; }
        std::fill(closest.begin(),closest.end(),Nearest{});
        const auto& a=links[i];
        for (Id j=0;j<links.size();++j)
        {
            const auto& b=links[j];
            if (stations[j].lever<1.f || a.strand==b.strand || a.parent==j || b.parent==i ||
                std::abs(stations[i].depth-stations[j].depth)>.24f) { continue; }
            const V delta=midpoint(b)-midpoint(a);
            const float dist=glm::length(delta);
            const float reach=.65f*(a.length+b.length);
            if (!(dist>1.e-6f && dist<reach)) { continue; }
            const V u=axis(a),v=axis(b);
            const float align=glm::dot(u,v);
            if (align<.65f || std::abs(glm::dot(delta,Unit(u+v,u)))>.65f*dist) { continue; }
            auto& slot=closest[b.strand];
            const float cost=dist/reach+.5f*(1.f-align);
            if (cost<slot.cost) { slot={j,cost}; }
        }
        auto& pair=adjacent[i];
        for (const auto candidate : closest)
        {
            if (candidate.cost<pair[0].cost) { pair[1]=pair[0]; pair[0]=candidate; }
            else if (candidate.cost<pair[1].cost) { pair[1]=candidate; }
        }
    }
    for (Id i=0;i<links.size();++i)
    {
        for (auto choice : adjacent[i])
        {
            const auto j=choice.id;
            if (j==None || j<=i || (adjacent[j][0].id!=i && adjacent[j][1].id!=i)) { continue; }
            const auto& a=links[i];
            const auto& b=links[j];
            const V t=Unit(axis(a)+axis(b),axis(a));
            const V d=midpoint(b)-midpoint(a);
            const float width=glm::length(d-t*glm::dot(d,t));
            const float depth=.5f*(stations[i].depth+stations[j].depth);
            seams.push_back({i,j,width,1.f-depth*depth});
        }
    }
}

// Discrete rod curvature is proportional to tan(angle/2). Scale
// curvature rather than the angle: a zero multiplier opens the joint,
// and a value of one reproduces the authored angular budget exactly.
float RelaxCone(float angle) const
{
    if (constraintScale_>=1.f) { return angle; }
    if (constraintScale_<=0.f) { return .5f*Tau; }
    return 2.f*std::atan2(std::tan(.5f*angle),constraintScale_);
}

float GuideCone(const Link& e,const MotionTuning& tune) const
{
    const auto& s=stations[size_t(&e-links.data())];
    const float geometry=HairCone(tune,e.length,e.radius);
    if (s.lever>=1.f) { return RelaxCone(geometry); }
    // Keep the attachment stiff. On a moving parent distribute the
    // squared angle budget over arc length: a chain of short pivots can
    // flex without letting any one of them fold the ribbon.
    const float share=(std::min)(1.f,2.f*s.lever);
    const float fraction=e.parent==None ? share : std::sqrt(share);
    return RelaxCone((std::min)(geometry,tune.limits.x*fraction));
}

void PredictGuide(Link& e,Q rest,V target,const MotionTuning& tune,const HairSegment& paint,
                  float dt,float scale,V air,const HairSettings& settings)
{
    const Id i=Id(&e-links.data());
    auto& s=stations[i];
    e.old=e.x;
    e.target=target;
    e.previous=e.rest;
    e.rest=rest;
    // Taper the mass, not the visible width. A thin end should not yank
    // a whole lock back when a length constraint or collision is resolved.
    e.massInv/=1.f-.55f*s.depth*s.depth;
    if (!e.connected)
    {
        // The moving constraint already transmits its parent's motion.
        // Measure imposed acceleration on the kinematic support alone.
        s.drive=HairImpulse((e.root-s.support)/dt,e.filteredSpeed,dt,.65f*settings.responseTime);
        s.support=e.root;
        const V omega=Log(rest*glm::conjugate(e.previous))/dt;
        HairImpulse(omega,e.filteredSpin,dt,.65f*settings.responseTime);
    }
    if (!(e.mobility>0.f))
    {
        e.x=target;
        e.q=rest;
        s.freeSpeed=(target-e.old)/dt;
        return;
    }
    // An unconstrained point already has unit inertia. The user gain
    // adjusts only the difference in acceleration of the moving support.
    const auto& anchor=stations[s.first];
    // Map the acceleration at the centre of a supported lock back to its
    // short attachment. A free guide keeps its full translational inertia.
    const float leverage=(std::min)(1.f,2.f*s.lever);
    const float inertia=tune.gain*paint.inertia*e.mobility*leverage;
    const V supportImpulse=Limit(anchor.drive,dt*scale*90.f);
    V v=e.velocity+(1.f-inertia)*supportImpulse;
    v.y-=9.81f*scale*settings.gravityScale*dt*leverage;
    const V axis=Unit(e.old-e.oldRoot,e.tangent);
    // Redirect a fraction of the incoming flow at the attachment. The
    // downstream fibre sees the wake, not the full incident flow. Use
    // the attachment frame so this also works during actual world travel.
    const V support=links[s.first].filteredSpeed;
    const V incident=air-support;
    const V horizontal(incident.x,0.f,incident.z);
    const float exposure=1.f-s.depth;
    const float speed=glm::length(horizontal);
    // Redirect the incident flow instead of adding a second independent
    // upwards wind. At zero deflection the original drag is unchanged.
    const float lift=settings.flowLift*exposure*exposure;
    const float shelter=settings.flowShelter*s.depth*s.depth;
    // Model air entrained by a moving attachment. Advect transverse
    // velocity along the guide with a bounded, implicit upwind step.
    // No clip phase, assumed gait, or delayed bone transforms are needed.
    const V heading=Unit(horizontal,V(0));
    const V inlet=support-heading*glm::dot(support,heading);
    const V upstream=e.connected ? stations[e.parent].wake : inlet;
    const float travel=speed*dt;
    s.wake=glm::mix(s.wake,upstream,travel/(travel+e.length));
    const float entrainment=speed/(speed+glm::length(inlet)+1.e-6f);
    const float along=std::sqrt((std::max)(0.f,1.f-lift*lift));
    const V redirect=(along-1.f)*horizontal+V(0,lift*speed,0);
    // The flow carried by the attachment also has a tangential component.
    // Use the measured angular velocity, so a stationary pivot rotating
    // in place contributes even when its translational speed is zero.
    // Bound entrainment by the guide's own transport budget. The ordinary
    // aerodynamic drag below still accounts for slip along a fibre.
    const auto& pivot=links[s.first];
    const V circulation=Limit(glm::cross(pivot.filteredSpin,e.old-pivot.oldRoot),e.maxSpeed);
    const V wind=air-v-shelter*horizontal+(1.f-shelter)*redirect+
                 settings.flowShelter*(entrainment*s.wake+circulation);
    const V axial=axis*glm::dot(axis,wind);
    const V cross=wind-axial;
    const float drag=HairDrag(dt,scale,settings);
    const float normalDrag=drag*glm::length(cross), skinDrag=.08f*drag*glm::length(axial);
    v+=leverage*(cross*(normalDrag/(1.f+normalDrag))+axial*(skinDrag/(1.f+skinDrag)));

    // Recover the acceleration relative to the moving support before
    // converting it to torque. Include drag, painted inertia and gravity.
    if (s.lever<1.f)
    { s.acceleration=(v-e.velocity-supportImpulse)/(leverage*dt); }
    const float omega=Tau*tune.frequency;
    // Preserve support at the base, then taper the bending frequency
    // over normalized arc length. The discrete beam factor still compensates
    // for subdivision, but a dense tip no longer behaves like a rigid beam.
    // The floor keeps short locks and single-segment forks unchanged.
    const float beam=(std::max)(1.f,s.spans*s.spans/3.516f);
    const float taper=glm::smoothstep(.08f,.65f,s.depth);
    const float factor=glm::mix(beam,(std::max)(1.f,.15f*beam),taper);
    const float material=.25f+3.f*paint.bending*paint.bending;
    const float bend=dt*omega*factor*material*(1.f-.65f*s.depth*s.depth)/std::sqrt(leverage);
    // XPBD compliance is inverse stiffness. Keep the authored
    // rest curvature; flattening the target would straighten the lock.
    s.bend=e.massInv/(std::max)(settings.constraintScale*bend*bend,1.e-8f);
    const float fixed=1.f-e.mobility;
    const float attach=settings.constraintScale*fixed*fixed*omega*dt/(std::max)(e.mobility,.001f);
    s.freeSpeed=(v+attach*((target-e.old)/dt))/(1.f+attach);
    e.x=e.old+dt*s.freeSpeed;
    if (settings.cohesion>0.f)
    { bundle.Add(e.x,e.old,e.bindTip,axis,e.strand,e.length,e.radius,e.massInv); }
}

// Constrain the change in unit tangent. The three gradients sum to zero,
// so correcting a bend cannot pull the entire lock back toward the head.
void Curve(Id i,const HairSettings& settings)
{
    auto& e=links[i];
    if (!(e.massInv>0.f)) { return; }
    auto* p=e.connected ? &links[e.parent] : nullptr;
    auto* g=p && p->connected ? &links[p->parent] : nullptr;
    const V base=Root(e);
    const float ratio=p ? e.length/p->length : 0.f;
    V strain;
    if (p)
    {
        const V axis=Unit(base-Root(*p),p->tangent);
        const Q rotation=Rotation(Q(p->tangent,axis));
        // The reference curvature is carried by the preceding tangent.
        // Shape memory changes the curvature, never the absolute position.
        const V turn=rotation*(e.tangent-p->tangent);
        const float retain=std::sqrt(settings.shapeMemory);
        strain=e.x-base-ratio*(base-Root(*p))-e.length*retain*turn;
    }
    else
    {
        const Q parent=e.parent==None ? Identity() : links[e.parent].q*glm::conjugate(links[e.parent].rest);
        strain=e.x-base-e.length*(parent*e.tangent);
    }
    const float w=e.massInv+(p ? (1.f+ratio)*(1.f+ratio)*p->massInv : 0.f)+
                  (g ? ratio*ratio*g->massInv : 0.f);
    const float alpha=stations[i].bend;
    const V delta=-(strain+alpha*e.lambda)/(w+alpha);
    e.lambda+=delta;
    e.x+=e.massInv*delta;
    if (p) { p->x-=(1.f+ratio)*p->massInv*delta; }
    if (g) { g->x+=ratio*g->massInv*delta; }
}

void Length(Link& e)
{
    const V axis=e.x-Root(e);
    const float other=e.connected ? links[e.parent].massInv : 0.f;
    if (!(e.massInv+other>0.f)) { return; }
    const V error=(axis-e.length*Unit(axis,e.tangent))/(e.massInv+other);
    e.x-=e.massInv*error;
    if (other>0.f) { links[e.parent].x+=other*error; }
}

// Slide longitudinally. Only constrain transverse strain outside a band.
// A soft shear limit prevents neighbours from being pulled across a part
// when they are sliding in opposite directions.
void Sheet(const Seam& seam,float strength,float dt)
{
    auto& a=links[seam.a];
    auto& b=links[seam.b];
    const V ra=Root(a),rb=Root(b);
    const V u=Unit(a.x-ra,a.tangent),v=Unit(b.x-rb,b.tangent);
    const float align=glm::dot(u,v);
    if (!(align>0.f)) { return; }
    const V axis=Unit(u+v,u);
    const V d=.5f*(a.x+ra-b.x-rb);
    const float axial=glm::dot(axis,d);
    const V lateral=d-axial*axis;
    const float width=glm::length(lateral);
    const float slip=.5f*(a.length+b.length);
    const float shear=axial-std::clamp(axial,-slip,slip);
    const float strain=width-std::clamp(width,.65f*seam.width,1.20f*seam.width);
    const float w=InverseMass(a,.5f)+InverseMass(b,.5f);
    if (!(w>0.f)) { return; }
    const float rate=dt*60.f*strength;
    const V impulse=(strain*Unit(lateral,V(0))+.15f*shear*axis)*(constraintScale_*rate*rate*seam.strength*align/w);
    a.x-=.5f*a.massInv*impulse;
    b.x+=.5f*b.massInv*impulse;
    if (a.connected) { auto& p=links[a.parent]; p.x-=.5f*p.massInv*impulse; }
    if (b.connected) { auto& p=links[b.parent]; p.x+=.5f*p.massInv*impulse; }
}

void SolveGuides(const MotionRig& rig,const HairSettings& settings,float dt)
{
    const float k=settings.constraintScale;
    constraintScale_=k;
    twistCarry_=1.f-k*settings.twist;
    for (auto i : order)
    {
        auto& e=links[i];
        if (e.massInv<=0.f) { continue; }
        const auto& tuning=rig.chains[e.strand].tuning;
        const auto& s=stations[i];
        const float loss=s.lever<1.f ? 2.f/std::sqrt((std::min)(1.f,2.f*s.lever)) :
                                       .36f+.65f*s.depth*s.depth;
        const float drag=-std::expm1(-dt*Tau*tuning.frequency*tuning.damping*loss*k);
        const V velocity=(e.x-e.old)/dt;
        // Damping acts on speed relative to the moving attachment.
        // Translation alone would damp away a rigid turn, forcing the
        // distal links to wind around the body. Leave wind in world space.
        const auto& anchor=links[s.first];
        const V rootSpeed=anchor.filteredSpeed+glm::cross(anchor.filteredSpin,e.old-anchor.oldRoot);
        e.x+=dt*drag*(rootSpeed-velocity);
    }
    // Dissipate differential motion, preserving common translation. The
    // pair impulse is split by inverse mass, including painted mobility.
    for (int pass=0;pass<2;++pass)
    {
        for (size_t k=0;k<order.size();++k)
        {
            auto& e=links[order[pass ? order.size()-1-k : k]];
            if (!e.connected) { continue; }
            auto& p=links[e.parent];
            const float w=e.massInv+p.massInv;
            if (!(w>0.f)) { continue; }
            const V difference=(e.x-e.old)-(p.x-p.old);
            const float exchange=-std::expm1(-dt*75.f*settings.shearDamping*constraintScale_);
            const V impulse=difference*(exchange/w);
            p.x+=p.massInv*impulse;
            e.x-=e.massInv*impulse;
        }
    }
    for (int pass=0;pass<10;++pass)
    {
        if (settings.sheetStrength>0.f && constraintScale_>0.f)
        { for (const auto& seam : seams) { Sheet(seam,settings.sheetStrength,dt); } }
        for (size_t k=0;k<order.size();++k)
        {
            const Id i=order[(pass&1) ? order.size()-1-k : k];
            if (constraintScale_>0.f) { Curve(i,settings); }
            Length(links[i]);
        }
        Contacts(rig,settings);
    }
    // Close the residual length error in chain order. Keep the free
    // centreline separate from the rig's limited FK rotations so that
    // clamping a short joint cannot kick a long tail every substep.
    for (auto i : order)
    {
        auto& e=links[i];
        const V base=Root(e);
        const V from=e.q*V(0,0,1);
        const auto parent=e.parent==None ? Identity() : links[e.parent].q*glm::conjugate(links[e.parent].rest);
        const Q local=parent*e.rest;
        const V reference=local*V(0,0,1);
        const auto& tune=rig.chains[e.strand].tuning;
        auto& s=stations[i];
        const float cone=e.massInv>0.f ? GuideCone(e,tune) : 0.f;
        const auto& support=links[s.first];
        const float maxStep=dt*(e.maxSpeed+glm::length(support.filteredSpeed));
        const V trial=e.old+Limit(e.x-e.old,maxStep);
        const Q swing=HairCurvature(Rotation(Q(reference,Unit(trial-base,from))),cone);
        Q transported=Rotation(swing*local);
        if (s.lever<1.f && cone>0.f)
        {
            // A fork swings in world space under the load of its subtree.
            // A uniform arm has centre of mass L/2 and inertia m*L^2/3.
            // Integrate angular velocity implicitly, then enforce the local
            // cone. This lets the daughters lag even while the head turns.
            const float omega=(e.parent==None ? 1.8f : 1.6f)*Tau*tune.frequency;
            const V arm=Unit(from,reference);
            const V torque=glm::cross(arm,s.acceleration)*(1.5f/s.reach);
            const V error=Log(Rotation(Q(arm,reference)));
            const float h=dt*omega;
            s.angularVelocity=(s.angularVelocity+dt*(k*omega*omega*error+torque))/
                              (1.f+k*2.f*tune.damping*h+k*h*h);
            const V expected=Exp(dt*s.angularVelocity)*arm;
            const Q delta=Rotation(Q(reference,expected));
            Q bend=HairCurvature(delta,cone);
            // Remove outward velocity at a hard stop, retaining sliding.
            const V axis=Log(delta);
            if (Sq(axis)>cone*cone)
            { s.angularVelocity-=axis*(std::max)(0.f,glm::dot(axis,s.angularVelocity)/Sq(axis)); }
            // Respect contact motion from the projected segment.
            if (e.hit) { bend=glm::slerp(bend,swing,-std::expm1(-55.f*dt)); }
            transported=Rotation(bend*local);
        }
        else { s.angularVelocity=V(0); }
        const V to=transported*V(0,0,1);
        e.x=base+to*e.length;
        const Q advected=Rotation(Q(from,to)*e.q);
        e.q=Rotation(glm::slerp(advected,transported,-std::expm1(-dt*Tau*(1.f+10.f*settings.twist)*k)));
        // Average the material frame in inertial space before the FK pass.
        // Averaging local joint angles instead would rotate the whole tail
        // instantly when the parent turns. Keep the attachment exact.
        const float tau=settings.responseTime*(.32f+.36f*s.depth)*e.mobility*k;
        s.filtered=HairFrame(s.filtered,e.q,dt,tau);
        s.material=HairFrame(s.material,s.filtered,dt,tau);
        UpdateGuideVelocity(e,dt);
    }
}

void UpdateGuideVelocity(Link& e,float dt)
{
    const auto& s=stations[size_t(&e-links.data())];
    const V velocity=(e.x-e.old)/dt;
    // Position projection can remove inward velocity but must not turn
    // deep initial overlap into an unbounded outward impulse.
    const auto& anchor=links[s.first];
    const float speed=glm::length(anchor.filteredSpeed);
    const float free=glm::length(s.freeSpeed);
    const float bound=(std::min)(speed+e.maxSpeed,(std::max)(speed,free));
    e.velocity=Limit(velocity,bound);
}
