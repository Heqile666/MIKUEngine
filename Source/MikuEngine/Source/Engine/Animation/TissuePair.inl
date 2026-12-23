// Included by FittedTissue.inl inside MIKU. Couple the two medial
// surfaces, not the overlapping rectangular cages surrounding them.
namespace tissue
{
    struct SurfacePair
    {
        struct Site
        {
            Index element;
            glm::vec4 weights;
            std::array<Index, 4> joints{};
            std::array<glm::vec4, 4> local{};
            V axis{};
            float inverseMass = 0.f;

            Site(const MeshSkinning& skin, const Patch& p, const Embedded& e)
                : element(e.element), weights(e.bary * (e.weight * p.tuning.weight))
            {
                const auto& w = skin.influences[e.vertex];
                const glm::vec4 position(skin.referenceVertices[e.vertex].position, 1.f);
                for (int k = 0; k < 4; ++k)
                {
                    const Index i = p.elements[element].id[k];
                    if (i >= p.fixed) { inverseMass += weights[k] * weights[k] / p.nodes[i].mass; }
                    if (w.weights[k] <= 0.f) { continue; }
                    joints[k] = w.joints[k];
                    local[k] = skin.skeleton.bones[joints[k]].inverseBind * (position * w.weights[k]);
                }
            }

            V Position(const std::vector<glm::mat4>& globals) const
            {
                V v(0);
                for (int k = 0; k < 4; ++k)
                {
                    if (local[k].w > 0.f) { v += V(globals[joints[k]] * local[k]); }
                }
                return v;
            }

            float Motion(const Patch& p) const
            {
                V dx(0);
                for (int k = 0; k < 4; ++k)
                {
                    const auto& n = p.nodes[p.elements[element].id[k]];
                    dx += weights[k] * (n.x - n.rest);
                }
                return glm::dot(dx, axis);
            }

            void Push(Patch& p, float impulse) const
            {
                for (int k = 0; k < 4; ++k)
                {
                    const Index i = p.elements[element].id[k];
                    if (i < p.fixed) { continue; }
                    auto& n = p.nodes[i];
                    const V delta = axis * (impulse * weights[k] / n.mass);
                    n.x = n.rest + Cap(n.x - n.rest + delta, (std::min)(n.limit, .5f * p.depth));
                }
            }
        };

        Index a, b;
        Site first, second;
        V normalA, normalB;
        float margin, gap = 0.f;

        static std::vector<SurfacePair> Bind(const MeshSkinning& skin, const std::vector<Patch>& patches)
        {
            std::vector<SurfacePair> pairs;
            for (Index i = 0; i < patches.size(); ++i)
            for (Index j = i + 1; j < patches.size(); ++j)
            {
                const auto &p = patches[i], &q = patches[j];
                if (p.thigh || q.thigh || p.authored || q.authored || p.side * q.side >= 0 ||
                    p.body != q.body || !(p.tuning.weight > 0.f && q.tuning.weight > 0.f)) { continue; }
                const V normal = Unit(q.center - p.center, V(0));
                const V mid = .5f * (q.center + p.center);
                const auto pos = [&](const Embedded& e) { return skin.referenceVertices[e.vertex].position; };
                // Work in the common bind pose. Match facing samples by tangent
                // distance and keep just one constraint for welded UV corners.
                std::set<std::array<int, 3>> seen;
                for (const auto& x : p.points)
                {
                    const V u = pos(x);
                    const float side = glm::dot(mid - u, normal);
                    if (x.weight < .1f || side <= 0.f || side > x.limit) { continue; }
                    const auto key = glm::ivec3(glm::round(u * 10000.f));
                    if (!seen.insert({key.x, key.y, key.z}).second) { continue; }
                    const Embedded* match = nullptr;
                    float best = .008f * .008f;
                    for (const auto& y : q.points)
                    {
                        if (y.weight < .1f || x.vertex == y.vertex || y.section != x.section) { continue; }
                        const V d = pos(y) - u;
                        const float gap = glm::dot(normal, d);
                        if (gap <= side || gap > x.limit * x.weight + y.limit * y.weight + .003f) { continue; }
                        const V t = d - gap * normal;
                        const float score = glm::dot(t,t) + .04f * gap * gap;
                        if (score < best) { best = score; match = &y; }
                    }
                    if (!match) { continue; }
                    const float rest = glm::dot(pos(*match) - u, normal);
                    pairs.push_back({i, j, Site(skin,p,x), Site(skin,q,*match),
                                     glm::transpose(p.basis) * normal, glm::transpose(q.basis) * normal,
                                     (std::min)(.003f, .7f * rest)});
                }
            }
            return pairs;
        }

        void Prepare(const std::vector<Patch>& patches, const std::vector<glm::mat4>& globals)
        {
            const auto &p = patches[a], &q = patches[b];
            const V normal = Unit(p.rotation * normalA + q.rotation * normalB, p.rotation * normalA);
            first.axis = glm::transpose(p.rotation) * normal;
            second.axis = glm::transpose(q.rotation) * normal;
            gap = glm::dot(second.Position(globals) - first.Position(globals), normal) - margin;
        }

        unsigned Project(std::vector<Patch>& patches) const
        {
            auto &p = patches[a], &q = patches[b];
            const float overlap = first.Motion(p) - second.Motion(q) - gap;
            const float w = first.inverseMass + second.inverseMass;
            if (!(overlap > 0.f && w > 1.e-9f)) { return 0; }
            // Equal and opposite compressive impulses. No tensile force or
            // tangential lock when the surfaces separate or slide.
            const float impulse = overlap / w;
            first.Push(p, -impulse);
            second.Push(q, impulse);
            return 1;
        }
    };
}
