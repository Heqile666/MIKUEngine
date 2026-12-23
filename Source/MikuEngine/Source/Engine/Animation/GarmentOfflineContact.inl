// Included inside GarmentOffline.cpp. A contact is an affine gap between two
// closest features. Body nodes follow the cloth indices and have zero mobility.
struct Contact
{
    glm::uvec4 nodes;
    glm::vec4 w;
    V n;
    float gap, thickness;
    bool body;
    V Difference(const Points& x) const
    {
        return (x[nodes[1]] - x[nodes[0]]) * w.y + (x[nodes[2]] - x[nodes[0]]) * w.z
             + (x[nodes[3]] - x[nodes[0]]) * w.w;
    }
};

struct Box
{
    V low, high;
    // A feature uses its thickest cloth vertex, with zero contribution from
    // body vertices. Parent boxes bound that same distance during traversal.
    float thickness;
    void Include(const Box& b)
    {
        low = glm::min(low, b.low);
        high = glm::max(high, b.high);
        thickness = (std::max)(thickness, b.thickness);
    }
    bool Overlaps(const Box& b) const
    {
        const float gap = (std::max)(thickness, b.thickness);
        return low.x - gap <= b.high.x && low.y - gap <= b.high.y && low.z - gap <= b.high.z &&
               high.x + gap >= b.low.x && high.y + gap >= b.low.y && high.z + gap >= b.low.z;
    }
};

// Flat BVHs on triangles and unique edges. Refit against both endpoints of
// the swept primitive. The common translational part of the sweep cancels.
template<class Primitive>
struct Tree
{
    struct Node { Box box; Id first, count, escape; };
    std::vector<Primitive> primitives;
    std::vector<Node> nodes;
    std::vector<Box> bounds;

    void Build(const Points& x)
    {
        nodes.clear();
        bounds.resize(primitives.size());
        if (!primitives.empty()) { Partition(x, 0, Id(primitives.size())); }
    }
    void Partition(const Points& x, Id first, Id count)
    {
        const auto index = Id(nodes.size());
        nodes.push_back({{}, first, count, 0});
        if (count > 6)
        {
            const auto centre = [&](const Primitive& f) {
                V p(0.f);
                for (int k = 0; k < f.length(); ++k) { p += x[f[k]]; }
                return p;
            };
            V lo(FLT_MAX), hi(-FLT_MAX);
            for (Id i = first; i < first + count; ++i)
            {
                const V p = centre(primitives[i]);
                lo = glm::min(lo, p); hi = glm::max(hi, p);
            }
            const V span = hi - lo;
            const int axis = span.y > span.x ? (span.z > span.y ? 2 : 1) : (span.z > span.x ? 2 : 0);
            auto begin = primitives.begin() + first;
            std::nth_element(begin, begin + count / 2, begin + count,
                [&](const Primitive& a, const Primitive& b) { return centre(a)[axis] < centre(b)[axis]; });
            nodes[index].count = 0;
            Partition(x, first, count / 2);
            Partition(x, first + count / 2, count - count / 2);
        }
        nodes[index].escape = Id(nodes.size());
    }
    void Refit(const std::vector<Box>& point)
    {
        for (Id i = 0; i < primitives.size(); ++i)
        {
            const auto f = primitives[i];
            Box b = point[f[0]];
            for (int k = 1; k < f.length(); ++k) { b.Include(point[f[k]]); }
            bounds[i] = b;
        }
        for (Id i = Id(nodes.size()); i-- > 0; )
        {
            auto& node = nodes[i];
            if (!node.count)
            {
                node.box = nodes[i + 1].box;
                node.box.Include(nodes[nodes[i + 1].escape].box);
            }
            else
            {
                node.box = bounds[node.first];
                for (Id j = 1; j < node.count; ++j) { node.box.Include(bounds[node.first + j]); }
            }
        }
    }
    template<class F>
    void Query(const Box& region, F visit) const
    {
        for (Id i = 0; i < nodes.size(); )
        {
            const auto& node = nodes[i];
            if (!region.Overlaps(node.box)) { i = node.escape; continue; }
            ++i;
            for (Id j = node.first; j < node.first + node.count; ++j)
            { if (region.Overlaps(bounds[j])) { visit(j); } }
        }
    }
};

V SegmentBary(const V& a, const V& b, const V& p)
{
    const V d = b - a;
    const float t = glm::clamp(glm::dot(p - a, d) / (std::max)(1.e-20f, Norm2(d)), 0.f, 1.f);
    return V(1.f - t, t, 0.f);
}

// Voronoi regions including the three edges. Also handles a triangle collapsing
// to a segment during a sweep.
glm::vec4 PointFace(const V& p, const V& a, const V& b, const V& c)
{
    const V ab = b - a, ac = c - a;
    const V normal = glm::cross(ab, ac);
    const float s = Norm2(normal);
    if (s > 1.e-24f)
    {
        const V projection = glm::cross(normal, p - a);
        const float y = glm::dot(ac, projection), z = -glm::dot(ab, projection);
        if (y >= 0.f && z >= 0.f && y + z <= s)
        { return {1.f, -(s - y - z) / s, -y / s, -z / s}; }
    }
    const auto u = SegmentBary(a, b, p), v = SegmentBary(b, c, p), w = SegmentBary(c, a, p);
    const float d = Norm2(p - a - u.y * ab), e = Norm2(p - b - v.y * (c - b)), f = Norm2(p - c + w.y * ac);
    if (d <= e && d <= f) { return {1.f, -u.x, -u.y, 0.f}; }
    if (e <= f) { return {1.f, 0.f, -v.x, -v.y}; }
    return {1.f, -w.y, 0.f, -w.x};
}

glm::vec4 EdgeEdge(const V& a, const V& b, const V& c, const V& d)
{
    const V u = b - a, v = d - c, w = c - a;
    const float uu = (std::max)(Norm2(u), 1.e-20f), vv = (std::max)(Norm2(v), 1.e-20f);
    const float uv = glm::dot(u, v), uw = glm::dot(u, w), vw = glm::dot(v, w);
    const float det = uu * vv - uv * uv;
    float s = det > 1.e-8f * uu * vv ? glm::clamp((uw * vv - uv * vw) / det, 0.f, 1.f) : 0.f;
    const float t = glm::clamp((uv * s - vw) / vv, 0.f, 1.f);
    s = glm::clamp((uw + uv * t) / uu, 0.f, 1.f);
    return {1.f - s, s, -(1.f - t), -t};
}

// Conservative advancement for linearly moving point-face and edge-edge pairs.
// Until the support planes cross, projecting relative velocities on the current
// separating axis yields a safe lower bound on time to contact. Use the axis at
// first contact even if the primitives exchanged sides by the end of the step.
template<bool Edges>
void Sweep(glm::uvec4 ids, const Points& old, const Points& x, const Points& reference,
           float thickness, bool body, bool continuous, std::vector<Contact>& output)
{
    // Discrete contacts still use the previous gap for existing overlaps.
    // Sample only the final geometry in that mode.
    const auto& start = continuous ? old : x;
    const V p0 = start[ids.x], p1 = start[ids.y], p2 = start[ids.z], p3 = start[ids.w];
    const V d0 = x[ids.x] - p0, d1 = x[ids.y] - p1, d2 = x[ids.z] - p2, d3 = x[ids.w] - p3;
    Contact hit{ids, {}, {}, thickness, thickness, body};
    float t = 0.f;
    for (int i = 0; i < 12; ++i)
    {
        const V a = p0 + d0 * t, b = p1 + d1 * t, c = p2 + d2 * t, d = p3 + d3 * t;
        const auto w = Edges ? EdgeEdge(a, b, c, d) : PointFace(a, b, c, d);
        const V offset = (b - a) * w.y + (c - a) * w.z + (d - a) * w.w;
        const float distance2 = Norm2(offset);
        const float distance = std::sqrt(distance2);
        if (distance < thickness + 2.e-6f)
        {
            // Endpoint-edge cases are covered by the point-face sweep. Reject
            // duplicate penalties from several incident edges at the same point.
            if (Edges && (w.x < 1.e-4f || w.y < 1.e-4f || w.z > -1.e-4f || w.w > -1.e-4f)) { return; }
            hit.w = w;
            if (distance2 < 1.e-18f)
            {
                // An exactly touching endpoint can still have a known side
                // at the previous pose. Never invent a normal at rest.
                if (continuous) { return; }
                const auto before = hit.Difference(old);
                if (Norm2(before) < 1.e-18f) { return; }
                hit.n = glm::normalize(before);
            }
            else { hit.n = offset / distance; }
            const float finalGap = glm::dot(hit.n, hit.Difference(x));
            if (finalGap >= thickness) { return; }
            // Folded panels and close-fitting trim can have sub-thickness gaps
            // in the reference asset. Do not inflate them on the first step.
            const float restGap2 = Norm2(hit.Difference(reference));
            if (restGap2 < thickness * thickness)
            {
                hit.gap = std::sqrt(restGap2);
                if (hit.gap < 1.e-5f || finalGap >= hit.gap) { return; }
            }
            // Never turn an existing overlap into a separating impulse.
            // Limit the gap to its previous value, allowing natural release.
            hit.gap = (std::min)(hit.gap, glm::dot(hit.n, hit.Difference(old)));
            if (finalGap >= hit.gap) { return; }
            output.push_back(hit);
            return;
        }
        if (!continuous) { return; }
        const float s0 = glm::dot(offset, d0), s1 = glm::dot(offset, d1);
        const float s2 = glm::dot(offset, d2), s3 = glm::dot(offset, d3);
        const float closing = Edges ? (std::max)(s2, s3) - (std::min)(s0, s1)
                                    : (std::max)({s1, s2, s3}) - s0;
        const float travel = distance * (distance - thickness);
        if (closing * (1.f - t) <= travel) { return; }
        t += travel / closing;
    }
}

struct Collision
{
    Tree<glm::uvec3> faces;
    Tree<glm::uvec2> edges;
    std::vector<Box> swept;
    std::vector<Id> batches;
    std::vector<std::vector<Contact>> lists;
    static constexpr Id BatchSize = 384;
    void Build(const Points& rest)
    {
        faces.Build(rest);
        edges.Build(rest);
        swept.resize(rest.size());
        batches.resize((rest.size() + edges.primitives.size() + BatchSize - 1) / BatchSize);
        std::iota(batches.begin(), batches.end(), Id(0));
        lists.resize(batches.size());
    }
    // A body edge may sort before a garment edge. Assign every mixed pair to
    // the garment edge and every self pair to its lower BVH index.
    void Detect(const Points& old, const Points& x, const Points& rest,
                Id count, const std::vector<float>& thickness, float defaultThickness,
                const ClothCollisionSettings& settings, std::vector<Contact>& result)
    {
        V translation(0.f);
        if (settings.continuous)
        {
            for (Id i = 0; i < count; ++i) { translation += x[i] - old[i]; }
            translation /= float(count);
        }
        for (Id i = 0; i < old.size(); ++i)
        {
            const V p = x[i] - translation;
            const float gap = i < count ? Painted(thickness, i, defaultThickness) : 0.f;
            const V start = settings.continuous ? old[i] : p;
            swept[i] = {glm::min(start, p), glm::max(start, p), gap};
        }
        faces.Refit(swept);
        edges.Refit(swept);
        const Id total = Id(x.size() + edges.primitives.size());
        // Each task appends only to its own list. Stable concatenation preserves
        // the same solve order irrespective of thread scheduling.
        std::for_each(std::execution::par, batches.begin(), batches.end(), [&](Id batch) {
            auto& out = lists[batch];
            out.clear();
            const Id end = (std::min)(total, (batch + 1) * BatchSize);
            for (Id i = batch * BatchSize; i < end; ++i)
            {
                if (i < x.size())
                {
                    faces.Query(swept[i], [&](Id j) {
                        const auto f = faces.primitives[j];
                        if ((f.x >= count && i >= count) || f.x == i || f.y == i || f.z == i) { return; }
                        const bool body = f.x >= count || i >= count;
                        if (!body && !settings.selfCollision) { return; }
                        const float radius = (std::max)(swept[i].thickness, faces.bounds[j].thickness);
                        Sweep<false>({i, f.x, f.y, f.z}, old, x, rest, radius, body, settings.continuous, out);
                    });
                }
                else
                {
                    const Id index = i - Id(x.size());
                    const auto e = edges.primitives[index];
                    if (e.x >= count) { continue; }
                    Box region = swept[e.x];
                    region.Include(swept[e.y]);
                    edges.Query(region, [&](Id j) {
                        const auto f = edges.primitives[j];
                        if ((f.x < count && (!settings.selfCollision || j <= index)) ||
                            e.x == f.x || e.x == f.y || e.y == f.x || e.y == f.y) { return; }
                        const float radius = (std::max)(region.thickness, edges.bounds[j].thickness);
                        Sweep<true>({e.x, e.y, f.x, f.y}, old, x, rest, radius, f.x >= count, settings.continuous, out);
                    });
                }
            }
        });
        result.clear();
        for (const auto& list : lists) { result.insert(result.end(), list.begin(), list.end()); }
    }
};
