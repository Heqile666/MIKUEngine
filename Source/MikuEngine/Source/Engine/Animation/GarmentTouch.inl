struct ClothTouchCapsule { V a, axis, lo, hi; float inv, radius, cover; };

// Resolve residual contact after lattice interpolation, skinning and fitted
// tissue. This pass is stateless: skipped frames and seeking have the same
// result as continuous playback. The GPU solver handles momentum and drag.
template<class Panel, class PositionFn, class ProjectFn>
void ResolveGarmentTouches(const Panel& panel, const std::vector<MotionTouch>& touches,
                           const std::vector<glm::mat4>& globals,
                           const ContactTree::Pose& body, const ContactTree::Pose& waist,
                           const PositionFn& current, const ProjectFn& project, std::vector<V>& delta,
                           std::vector<ClothTouchCapsule>& shapes)
{
    ContactTree::Box bounds;
    float gap=0.f;
    const auto count=static_cast<Index>(panel.samples.size());
    for (Index i=0;i<count;++i)
    {
        bounds.Add(current(i));
        gap=(std::max)(gap,panel.samples[i].thickness);
    }
    for (const auto& touch : touches)
    {
        const auto& c=touch.shape;
        if (c.a>=globals.size() || c.b>=globals.size()) { continue; }
        const auto& u=globals[c.a];
        const auto& v=globals[c.b];
        const float scale=ContactScale(u,v);
        const float r=c.radius*scale;
        if (!(r>0.f)) { continue; }
        const V a(u*glm::vec4(c.offsetA,1)), b(v*glm::vec4(c.offsetB,1));
        const float cover=(std::max)(gap,scale*touch.lining);
        const V lo=glm::min(a,b)-(r+cover), hi=glm::max(a,b)+(r+cover);
        if (glm::any(glm::lessThan(hi,bounds.lo)) || glm::any(glm::greaterThan(lo,bounds.hi))) { continue; }
        shapes.push_back({a,b-a,lo,hi,1.f/(std::max)(1.e-12f,Sqr(b-a)),r,scale*touch.lining});
    }
    if (shapes.empty()) { return; }

    // Keep the displacement coherent across normal/UV splits. Do not bend
    // a rigid fitting or move any of the skin-tight anchor vertices.
    std::vector<float> freedom(count);
    for (Index i=0;i<count;++i) { freedom[i]=panel.samples[i].freedom; }
    for (const auto& [first,end] : panel.trim) { std::fill(freedom.begin()+first,freedom.begin()+end,0.f); }
    const auto contact=[&](Index i,V p) {
        V correction(0.f);
        for (const auto& c : shapes)
        {
            if (glm::any(glm::lessThan(p,c.lo)) || glm::any(glm::greaterThan(p,c.hi))) { continue; }
            const V d=p-c.a;
            const V offset=d-c.axis*glm::clamp(glm::dot(d,c.axis)*c.inv,0.f,1.f);
            const float r=c.radius+panel.samples[i].thickness;
            const float d2=Sqr(offset);
            if (d2>=r*r || d2<1.e-14f) { continue; }
            const V step=offset*(r/std::sqrt(d2)-1.f);
            if (Sqr(step)>Sqr(correction)) { correction=step; }
        }
        return correction;
    };
    std::vector<V> move(count,V(0.f));
    bool hit=false;
    for (Index i=0;i<count;++i)
    {
        if (!(freedom[i]>0.f)) { continue; }
        move[i]=contact(i,current(i))*freedom[i];
        hit|=Sqr(move[i])>1.e-14f;
    }
    if (!hit) { return; }
    const auto original=delta;
    std::vector<V> sum(count);
    std::vector<float> degree(count);
    for (int pass=0;pass<3;++pass)
    {
        std::fill(sum.begin(),sum.end(),V(0.f));
        std::fill(degree.begin(),degree.end(),0.f);
        const auto spread=[&](const auto& edges) {
            for (const auto e : edges)
            {
                sum[e.x]+=move[e.y]; sum[e.y]+=move[e.x];
                ++degree[e.x]; ++degree[e.y];
            }
        };
        spread(panel.contactEdges);
        spread(panel.waistEdges);
        for (Index i=0;i<count;++i)
        {
            if (freedom[i]<=0.f || (Sqr(move[i])<1.e-14f && Sqr(sum[i])<1.e-14f)) { continue; }
            const auto& s=panel.samples[i];
            delta[i]=original[i];
            const V start=current(i);
            V step=move[i];
            if (degree[i]>0.f) { step=glm::mix(step,sum[i]*(freedom[i]/degree[i]),.55f); }
            step+=contact(i,start+step)*freedom[i];
            project(i,step);

            // Skin takes priority when the gap between a finger and the
            // body closes. Preserve the incoming side, even if the closest
            // point on a thin limb switches sides during the correction.
            const auto& tree=s.waist ? waist : body;
            ContactTree::Pose::Probe support{};
            const float reach=glm::length(current(i)-start)+s.thickness;
            tree.Push(start,s.thickness,reach,support);
            const float inward=glm::dot(current(i)-start,support.n);
            if (inward<(std::min)(0.f,support.depth))
            { project(i,support.n*((std::min)(0.f,support.depth)-inward)); }
            ContactTree::Pose::Probe check{};
            const V back=tree.Push(current(i),s.thickness,reach,check);
            if (Sqr(back)>1.e-14f && support.depth<=0.f) { project(i,back); }
            move[i]=delta[i]-original[i];
        }
    }
}

// Fitted contact and the final hand projection can both separate adjacent
// vertices after the sheet's stretch pass. Resolve the *additional* tension
// only, accounting for the incoming animation and retaining painted bounds.
template<class Panel, class PositionFn, class RestFn, class ProjectFn>
void ResolveContactStrain(const Panel& panel, const PositionFn& current,
                          const RestFn& animated, const ProjectFn& project,
                          const std::vector<ClothTouchCapsule>& shapes,
                          const ContactTree::Pose& body, const ContactTree::Pose& waist)
{
    if (panel.strainEdges.empty()) { return; }
    const auto count=static_cast<Index>(panel.samples.size());
    std::vector<V> position(count), source(count);
    std::vector<float> freedom(count);
    for (Index i=0;i<count;++i)
    {
        position[i]=current(i);
        source[i]=animated(i);
        const auto& s=panel.samples[i];
        freedom[i]=s.radius>0.f && s.unpinned ? s.freedom : 0.f;
    }
    for (const auto& [first,end] : panel.trim) { std::fill(freedom.begin()+first,freedom.begin()+end,0.f); }
    // Keep normal folding and local compression with the sheet solver.
    // A separation larger than the original span is a projection spike.
    // Ramp in its correction so grazing contact cannot switch an entire
    // panel between two solutions from one frame to the next.
    std::vector<float> active(count);
    for (const auto& [a,b,limit] : panel.strainEdges)
    {
        const float length2=Sqr(position[a]-position[b]);
        if (length2<=4.f*limit*limit) { continue; }
        const float allowed=(std::max)(limit,1.075f*glm::distance(source[a],source[b]));
        if (allowed<1.e-6f) { continue; }
        const float gain=glm::smoothstep(2.f,3.f,std::sqrt(length2)/allowed);
        active[a]=(std::max)(active[a],gain);
        active[b]=(std::max)(active[b],gain);
    }
    struct Edge { Index a,b; float limit2; };
    std::vector<Edge> edges;
    for (const auto& [a,b,limit] : panel.strainEdges)
    {
        if (!active[a] && !active[b]) { continue; }
        edges.push_back({a,b,(std::max)(1.075f*1.075f*Sqr(source[b]-source[a]),limit*limit)});
    }
    if (edges.empty()) { return; }
    for (Index i=0;i<count;++i) { if (!active[i]) { freedom[i]=0.f; } }
    for (int pass=0;pass<8;++pass)
    {
        bool changed=false;
        for (const auto& [a,b,maximum2] : edges)
        {
            const float weight=freedom[a]+freedom[b];
            if (!(weight>0.f)) { continue; }
            const V span=position[b]-position[a];
            const float length2=Sqr(span);
            if (length2<=maximum2+1.e-9f) { continue; }
            const V step=span*((1.f-std::sqrt(maximum2/length2))/weight);
            position[a]+=freedom[a]*step;
            position[b]-=freedom[b]*step;
            changed=true;
        }
        if (!changed) { break; }
    }
    for (Index i=0;i<count;++i)
    {
        if (!(freedom[i]>0.f)) { continue; }
        const V p=current(i);
        V move=active[i]*(position[i]-p);
        if (Sqr(move)<1.e-12f) { continue; }
        const auto& s=panel.samples[i];
        const auto& tree=s.waist ? waist : body;
        const float reach=glm::length(move)+s.thickness;
        ContactTree::Pose::Probe support{};
        tree.Push(p,s.thickness,reach,support);
        const float margin=(std::min)(0.f,support.depth);
        const float travel=glm::dot(move,support.n);
        if (travel<margin) { move+=support.n*(margin-travel); }
        bool clear=true;
        for (const auto& c : shapes)
        {
            const V radial=p-c.a-c.axis*glm::clamp(glm::dot(p-c.a,c.axis)*c.inv,0.f,1.f);
            if (Sqr(radial)<Sqr(c.radius+c.cover+reach)) { clear=false; break; }
        }
        if (clear) { project(i,move); }
    }
}
