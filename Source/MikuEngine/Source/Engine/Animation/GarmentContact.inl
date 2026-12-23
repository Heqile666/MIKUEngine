// The simulation lattice does not include fine seams, trim or post-skin
// deformations. Refit the same collider triangles to the composed render pose.
// The immutable topology is shared with the binding, never the frame bounds.
struct ContactTree
{
    struct Branch { Index start, count, left = 0, right = 0; };
    struct Box
    {
        V lo{FLT_MAX}, hi{-FLT_MAX};
        void Add(V p) { lo = glm::min(lo,p); hi = glm::max(hi,p); }
        float Distance2(V p) const { return Sqr(p - glm::clamp(p,lo,hi)); }
    };
    std::vector<Index> faces;
    std::vector<Branch> branches;

    Index Build(const std::vector<SceneVertex>& vertices, Index start, Index count)
    {
        const Index id = static_cast<Index>(branches.size());
        branches.push_back({start,count});
        if (count <= 6) { return id; }
        const auto center = [&](Index i) {
            return vertices[i].position + vertices[i+1].position + vertices[i+2].position;
        };
        Box bounds;
        for (Index j = start; j < start+count; ++j) { bounds.Add(center(faces[j])); }
        const V size = bounds.hi-bounds.lo;
        int axis = size.x > size.y ? 0 : 1;
        if (size.z > size[axis]) { axis = 2; }
        const Index half = count/2;
        auto first = faces.begin()+start;
        std::nth_element(first,first+half,first+count,[&](Index a,Index b) { return center(a)[axis]<center(b)[axis]; });
        const auto left = Build(vertices,start,half);
        const auto right = Build(vertices,start+half,count-half);
        branches[id].left = left;
        branches[id].right = right;
        return id;
    }

    struct Pose
    {
        const ContactTree& tree;
        const std::vector<SceneVertex>& vertices;
        std::vector<Box> boxes;
        Pose(const ContactTree& t, const std::vector<SceneVertex>& v) : tree(t), vertices(v), boxes(t.branches.size())
        {
            for (size_t i = boxes.size(); i-- > 0;)
            {
                const auto& b = tree.branches[i];
                if (b.left)
                {
                    boxes[i].lo = glm::min(boxes[b.left].lo,boxes[b.right].lo);
                    boxes[i].hi = glm::max(boxes[b.left].hi,boxes[b.right].hi);
                }
                else for (Index j=b.start; j<b.start+b.count; ++j)
                {
                    const auto k=tree.faces[j];
                    for (Index c=0;c<3;++c) { boxes[i].Add(vertices[k+c].position); }
                }
            }
        }
        struct Hit { float d2; V offset{}, normal{}; Index face=Missing; V bary{}; };
        void Query(Index i, V p, Hit& hit) const
        {
            const auto& b=tree.branches[i];
            if (b.left)
            {
                const float l=boxes[b.left].Distance2(p), r=boxes[b.right].Distance2(p);
                if ((std::min)(l,r)<hit.d2) { Query(l<r ? b.left : b.right,p,hit); }
                if ((std::max)(l,r)<hit.d2) { Query(l<r ? b.right : b.left,p,hit); }
                return;
            }
            for (Index j=b.start; j<b.start+b.count; ++j)
            {
                const auto k=tree.faces[j];
                const auto &a=vertices[k], &v=vertices[k+1], &c=vertices[k+2];
                if (Sqr(glm::cross(v.position-a.position,c.position-a.position)) < 1.e-18f) { continue; }
                const auto w=ClosestTriangleWeights(p,a.position,v.position,c.position);
                const V d=p-(a.position*w.x+v.position*w.y+c.position*w.z);
                const float d2=Sqr(d);
                if (d2<hit.d2) { hit={d2,d,a.normal*w.x+v.normal*w.y+c.normal*w.z,k,w}; }
            }
        }
        // A nearby panel must stay on its original side of a moving limb,
        // even when the closest face has switched to the opposite side.
        // Taper the tangent plane away from its original patch so loose
        // parts can still slide around the body.
        V Backstop(V p, Index face, V w, float gap, float extent) const
        {
            if (face==Missing) { return V(0); }
            const auto &a=vertices[face], &b=vertices[face+1], &c=vertices[face+2];
            const V d=p-(w.x*a.position+w.y*b.position+w.z*c.position);
            V n=w.x*a.normal+w.y*b.normal+w.z*c.normal;
            if (Sqr(n)<1.e-12f) { return V(0); }
            n=glm::normalize(n);
            const float height=glm::dot(d,n);
            if (height>=gap) { return V(0); }
            const float falloff=1.f-glm::smoothstep(extent*.5f,extent,glm::length(d-height*n));
            return n*((gap-height)*falloff);
        }
        // Cache a local contact plane only during the sweeps of this pose.
        // Requery the hierarchy after sliding more than a fraction of a cell.
        struct Probe
        {
            V at{}, n{};
            float radius2=0.f, depth=0.f;
        };
        V Push(V p, float gap, float reach, Probe& probe) const
        {
            if (Sqr(p-probe.at)<probe.radius2)
            { return probe.n*(std::max)(0.f,probe.depth-glm::dot(p-probe.at,probe.n)); }
            Hit hit{reach*reach};
            Query(0,p,hit);
            probe={p,V(0),Sqr((std::max)(0.f,std::sqrt(hit.d2)-gap)),0.f};
            const float n2=Sqr(hit.normal);
            if (n2 < 1.e-12f) { return V(0); }
            V n=hit.normal/std::sqrt(n2);
            const float distance=std::sqrt(hit.d2);
            const float side=glm::dot(hit.offset,n);
            // On an open body cut, the nearest edge can be far along the
            // tangent plane. Avoid treating that space as solid.
            if (std::abs(side) < .5f*distance) { return V(0); }
            probe={p,n,side>gap ? (std::max)(probe.radius2,Sqr(Pitch*.35f)) : Sqr(Pitch*.35f),gap-side};
            return n * (std::max)(0.f,gap-side);
        }
    };
};
