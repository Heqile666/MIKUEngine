#pragma once

#include "TriangleProjection.h"
#include "HairDynamics.h"
#include <array>
#include <map>
#include <memory>
#include <cfloat>

namespace MIKU
{
    // A character owns its contact history. Geometry here is a snapshot,
    // never a pointer into a renderer, a world pose or a streamed level.
    class HairObstacles
    {
        using V=glm::vec3;
        using M=glm::mat4;
        using Id=std::uint32_t;
        static V Point(const M& m,V p) { return V(m*glm::vec4(p,1.f)); }
        static float Sq(V v) { return glm::dot(v,v); }
        struct Box
        {
            V lo{FLT_MAX},hi{-FLT_MAX};
            void Add(V p) { lo=glm::min(lo,p); hi=glm::max(hi,p); }
            bool Overlap(V a,V b) const
            { return glm::all(glm::lessThanEqual(a,hi)) && glm::all(glm::greaterThanEqual(b,lo)); }
            bool Contains(V a,V b) const
            { return glm::all(glm::greaterThanEqual(a,lo)) && glm::all(glm::lessThanEqual(b,hi)); }
            float Distance2(V p) const { return Sq(p-glm::clamp(p,lo,hi)); }
        };
        struct Face { V a,b,c; };
        struct Node { Box box; Id first,count,left=0,right=0; };
        struct Hit { float d2=FLT_MAX,t=1.f; V delta{},normal{}; unsigned exits=0; };

        struct Shape
        {
            std::vector<Face> faces;
            std::vector<Node> nodes;
            M previous{1.f},current{1.f},from{1.f},to{1.f},back{1.f};
            bool closed=false;
            std::weak_ptr<const void> geometry;
            std::vector<size_t> sections;
            Box region,localBounds;

            // A single stage can span both a distant backdrop and the floor.
            // Cache the bounds of triangles near this actor. Keep the full
            // tree for sweeps from outside the region and closed volumes.
            void Focus(V lo,V hi)
            {
                if (closed || faces.size()<32 || region.Contains(lo,hi)) { return; }
                region={lo-.125f*(hi-lo),hi+.125f*(hi-lo)};
                const V center=.5f*(lo+hi);
                const float radius2=Sq(region.hi-center);
                localBounds=Box{};
                for (const auto& f : faces)
                {
                    Box box;
                    box.Add(f.a); box.Add(f.b); box.Add(f.c);
                    if (!region.Overlap(box.lo,box.hi)) { continue; }
                    const V w=ClosestTriangleWeights(center,f.a,f.b,f.c);
                    if (Sq(f.a*w.x+f.b*w.y+f.c*w.z-center)>radius2) { continue; }
                    localBounds.Add(box.lo); localBounds.Add(box.hi);
                }
            }

            Id Build(Id start,Id count)
            {
                const Id id=Id(nodes.size());
                nodes.push_back({{},start,count});
                auto& box=nodes[id].box;
                for (Id i=start;i<start+count;++i)
                {
                    const auto& f=faces[i];
                    box.Add(f.a); box.Add(f.b); box.Add(f.c);
                }
                if (count<=6) { return id; }
                const V span=box.hi-box.lo;
                int axis=span.y>span.x ? 1 : 0;
                if (span.z>span[axis]) { axis=2; }
                const auto center=[axis](const Face& f) { return f.a[axis]+f.b[axis]+f.c[axis]; };
                auto first=faces.begin()+start;
                const Id half=count/2;
                std::nth_element(first,first+half,first+count,[&](const Face& a,const Face& b){return center(a)<center(b);});
                const auto a=Build(start,half), b=Build(start+half,count-half);
                nodes[id].left=a; nodes[id].right=b;
                return id;
            }

            // A parity test is only valid for a watertight mesh. Weld split
            // normals/UVs by position. Open panels remain two sided.
            bool Closed() const
            {
                using Key=std::array<float,3>;
                std::map<std::pair<Key,Key>,unsigned> edges;
                for (const auto& f : faces)
                {
                    const V v[]={f.a,f.b,f.c,f.a};
                    for (int j=0;j<3;++j)
                    {
                        Key a{v[j].x,v[j].y,v[j].z},b{v[j+1].x,v[j+1].y,v[j+1].z};
                        if (b<a) { std::swap(a,b); }
                        ++edges[{a,b}];
                    }
                }
                for (const auto& e : edges) { if (e.second!=2) { return false; } }
                return true;
            }

            // Relative segment against a stationary triangle. The swept
            // query keeps the first side hit even if a thin panel crossed
            // the complete thickness of the lock during this step.
            static float Intersect(const Face& f,V start,V d)
            {
                const V u=f.b-f.a,v=f.c-f.a,p=glm::cross(d,v);
                const float det=glm::dot(u,p);
                if (std::abs(det)<1.e-12f) { return FLT_MAX; }
                const V s=start-f.a;
                const float x=glm::dot(s,p)/det;
                if (x<0.f || x>1.f) { return FLT_MAX; }
                const V q=glm::cross(s,u);
                const float y=glm::dot(d,q)/det;
                if (y<0.f || x+y>1.f) { return FLT_MAX; }
                const float t=glm::dot(v,q)/det;
                return t>0.f ? t : FLT_MAX;
            }
            void Query(Id id,V old,V point,Hit& hit,bool volume) const
            {
                const auto& node=nodes[id];
                const auto& box=node.box;
                const bool sweep=box.Overlap(glm::min(old,point),glm::max(old,point));
                const bool nearby=box.Distance2(point)<hit.d2;
                // A non-axis-aligned ray reduces coincidences at grid vertices.
                const V ray(1.f,.17329f,.32149f);
                if (volume)
                {
                    const V a=(box.lo-point)/ray,b=(box.hi-point)/ray;
                    volume=(std::max)({a.x,a.y,a.z,0.f})<=(std::min)({b.x,b.y,b.z});
                }
                if (!nearby && !sweep && !volume) { return; }
                if (node.left)
                {
                    Query(node.left,old,point,hit,volume);
                    Query(node.right,old,point,hit,volume);
                    return;
                }
                for (Id i=node.first;i<node.first+node.count;++i)
                {
                    const auto& f=faces[i];
                    if (volume && Intersect(f,point,ray)<FLT_MAX) { ++hit.exits; }
                    if (sweep)
                    {
                        const float t=Intersect(f,old,point-old);
                        if (t<hit.t)
                        {
                            hit.t=t;
                            const V n=glm::normalize(glm::cross(f.b-f.a,f.c-f.a));
                            hit.normal=glm::dot(n,point-old)>0.f ? -n : n;
                        }
                    }
                    if (!nearby) { continue; }
                    const V w=ClosestTriangleWeights(point,f.a,f.b,f.c);
                    const V delta=point-(f.a*w.x+f.b*w.y+f.c*w.z);
                    if (Sq(delta)<hit.d2)
                    {
                        hit.d2=Sq(delta);
                        hit.delta=delta;
                        if (hit.d2<1.e-14f && hit.t==1.f)
                        {
                            const V n=glm::normalize(glm::cross(f.b-f.a,f.c-f.a));
                            hit.normal=glm::dot(n,point-old)>0.f ? -n : n;
                        }
                    }
                }
            }

            V Push(V start,V end,float gap,float friction) const
            {
                const V a=Point(from,start),b=Point(to,end);
                const auto& box=nodes[0].box;
                const V lo=glm::min(a,b)-V(gap),hi=glm::max(a,b)+V(gap);
                if (!box.Overlap(lo,hi) || (region.Contains(lo,hi) && !localBounds.Overlap(lo,hi))) { return V(0); }
                Hit h;
                const bool volume=closed && box.Overlap(b,b);
                if (!volume) { h.d2=gap*gap; }
                Query(0,a,b,h,volume);
                const V travel=b-a;
                if (h.t<1.f && closed && box.Overlap(a,a))
                {
                    Hit startHit;
                    startHit.d2=0.f;
                    Query(0,a,a,startHit,true);
                    if (startHit.exits%2) { h.t=1.f; } // Allow a point inside to leave.
                }
                if (h.t<1.f)
                {
                    const float depth=gap-(1.f-h.t)*glm::dot(h.normal,travel);
                    return glm::mat3(back)*HairContactStep(h.normal,depth,travel,friction);
                }
                const float distance=std::sqrt(h.d2);
                const float sign=h.exits%2 ? -1.f : 1.f;
                const float depth=gap-sign*distance;
                if (!(depth>0.f)) { return V(0); }
                const V n=distance>1.e-7f ? h.delta*(sign/distance) : h.normal;
                return glm::mat3(back)*HairContactStep(n,depth,travel,friction);
            }

            void Interval(float begin,float end)
            {
                const auto map=[&](float t) {
                    if (t==1.f || previous==current) { return M(1.f); }
                    const M at=previous*(1.f-t)+current*t;
                    return std::abs(glm::determinant(glm::mat3(at)))>1.e-10f ? current*glm::inverse(at) : M(1.f);
                };
                from=map(begin); to=map(end); back=glm::inverse(to);
            }
        };
        using Key=std::pair<Id,size_t>;
        std::map<Key,M> last,now;
        std::map<Key,Shape> shapes,cache;
    public:
        M actor{1.f},inverse{1.f};
        bool continuous=false;
        std::uint64_t frame=0;
        bool Empty() const { return shapes.empty(); }
        void Suspend()
        {
            last.clear(); now.clear();
            shapes.clear(); cache.clear();
            continuous=false;
        }
        void Begin(const M& world,bool reset)
        {
            ++frame;
            actor=world;
            inverse=glm::inverse(actor);
            cache.swap(shapes); shapes.clear();
            last.swap(now); now.clear();
            if (reset) { last.clear(); }
            continuous=!last.empty();
        }
        template<class Enumerate>
        void Add(Id entity,size_t instance,const M& transform,const V& lo,const V& hi,
                 V localLo,V localHi,Enumerate enumerate,
                 const std::shared_ptr<const void>& geometry={},const std::vector<size_t>& sections={})
        {
            const Key key{entity,instance};
            now[key]=transform;
            const auto it=last.find(key);
            const M previous=it==last.end() ? transform : it->second;
            Box swept;
            for (int i=0;i<8;++i)
            {
                const V p(i&1 ? localLo.x : localHi.x,i&2 ? localLo.y : localHi.y,i&4 ? localLo.z : localHi.z);
                swept.Add(Point(previous,p)); swept.Add(Point(transform,p));
            }
            if (!swept.Overlap(lo,hi)) { return; }
            // Keep the complete static mesh. Clipping a solid to the actor's
            // query box changes its parity and invalidates interior tests.
            auto saved=cache.find(key);
            if (geometry && saved!=cache.end() && saved->second.current==transform &&
                saved->second.geometry.lock()==geometry && saved->second.sections==sections)
            {
                saved->second.previous=previous;
                saved->second.Focus(lo,hi);
                shapes.insert(cache.extract(saved));
                return;
            }
            Shape s;
            s.previous=previous; s.current=transform;
            s.geometry=geometry; s.sections=sections;
            enumerate([&](V a,V b,V c) {
                a=Point(transform,a); b=Point(transform,b); c=Point(transform,c);
                if (!(Sq(glm::cross(b-a,c-a))>1.e-18f)) { return; }
                s.faces.push_back({a,b,c});
            });
            if (s.faces.empty()) { return; }
            s.closed=s.Closed();
            if (geometry) { s.Focus(lo,hi); }
            s.Build(0,Id(s.faces.size()));
            shapes.emplace(key,std::move(s));
        }
        void Interval(float begin,float end)
        { for (auto& s : shapes) { s.second.Interval(begin,end); } }
        V Push(V old,V point,float gap,float friction) const
        {
            V d(0.f);
            for (const auto& s : shapes) { d+=s.second.Push(old,point+d,gap,friction); }
            return d;
        }
        V Project(V old,V point,float gap) const
        { return glm::mat3(inverse)*Push(old,Point(actor,point),gap,0.f); }
    };
}
