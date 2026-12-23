// Compiled to cs_5_0 in memory once per process. No data files or shader
// search paths are needed at run time. Structures mirror GarmentGpu.cpp.
R"GPU(
struct TouchPose
{
    float4 a, b; // w = radius, friction
    float4 oldA, oldB, lo, hi;
};
cbuffer Params : register(b0)
{
    uint count, faceCount, clothFaces, hashMask;
    float h, decay, frequencySq, gain;
    float warp, weft, shear, bend;
    float density, thickness, friction, buckling;
    float3 gravity; float floorY;
    float travel, cellSize, stepFraction, drag;
    float4 rowX, rowY, rowZ;
    float maxPaintThickness;
    uint fitting, collisionFlags;
    float recovery;
    float3 air;
    float foldSupport;
    uint touchCount; uint3 padding;
    TouchPose touches[64];
};
bool continuousBody() { return (collisionFlags & 1u) != 0; }
bool selfCollision() { return (collisionFlags & 2u) != 0; }
struct Node
{
    float3 rest; float mobility;
    uint begin, split, end, panel;
    float area, span, leash; uint pin;
    float follow, maxDistance, shell;
    uint bodyFace; float3 bary; float extent;
};
struct Face
{
    uint3 ids; float area;
    float3 du; float3 dv;
};
struct Fold
{
    uint4 ids;
    float angle, aspect;
};
struct History
{
    float3 x, velocity;
    float3 target, targetSpeed;
    float3 prediction;
    float3 normal;
};
struct Plane
{
    float3 n; float offset;
    float3 move;
};
struct Pair { Plane body, cloth, layer, touch; float touchFriction; };
struct Result { float3 x; uint flags; float change; };
StructuredBuffer<Node> node : register(t0);
StructuredBuffer<Face> face : register(t1);
StructuredBuffer<Fold> hinge : register(t2);
StructuredBuffer<uint> ring : register(t3);
StructuredBuffer<float3> target : register(t4);
StructuredBuffer<float3> lastBody : register(t5);
RWStructuredBuffer<History> history : register(u0);
RWStructuredBuffer<float3> p : register(u1);
RWStructuredBuffer<float3> q : register(u2);
RWStructuredBuffer<Pair> contacts : register(u3);
RWStructuredBuffer<uint> heads : register(u4);
RWStructuredBuffer<uint> links : register(u5);
RWStructuredBuffer<Result> results : register(u6);

float3 transformPoint(float3 v, float w)
{
    float4 r = float4(v,w);
    return float3(dot(rowX,r), dot(rowY,r), dot(rowZ,r));
}
float norm2(float3 v) { return dot(v,v); }
float3 capped(float3 d, float limit) { return d * min(1,limit * rsqrt(max(1e-18,norm2(d)))); }
float travelRadius(Node a) { return (a.maxDistance < 0 ? travel : a.maxDistance)*a.mobility; }
float clearance(Node a) { return a.shell < 0 ? thickness : a.shell; }
// The wider cloth feature sets a single total gap. Body nodes add no thickness.
float faceClearance(uint3 t)
{
    return max(clearance(node[t.x]),max(clearance(node[t.y]),clearance(node[t.z])));
}
// Long-wavelength attachment is integrated before the local shell sweeps.
// This keeps the GPU predictor stable even when tension cannot cross a long
// panel in one step. Gravity from the player already includes the static fit.
float support(Node a) { return 5*frequencySq*a.follow*a.follow/max(.04,a.mobility*a.mobility); }

[numthreads(128,1,1)]
void Seed(uint i : SV_DispatchThreadID)
{
    if (i >= count) return;
    History v = (History)0;
    v.x = v.target = target[i];
    history[i] = v;
}

)GPU"
R"GPU(
[numthreads(128,1,1)]
void Predict(uint i : SV_DispatchThreadID)
{
    if (i >= count) return;
    History d = history[i];
    float3 x = transformPoint(d.x,1);
    float3 velocity = transformPoint(d.velocity,0);
    float3 speed = (target[i] - transformPoint(d.target,1))/h;
    float3 motion = speed - transformPoint(d.targetSpeed,0);
    // Apply pressure normal to the last converged sheet. Relative speed
    // and area density determine the load, even in in-place locomotion.
    float3 n=transformPoint(d.normal,0);
    n*=rsqrt(max(1e-18,norm2(n)));
    Node a=node[i];
    // Nearby skin shields the inside of a fold. Free panels see the
    // full relative flow once they separate from their contact patch.
    float exposure=1;
    if(a.extent>0)
    {
        uint3 ids=face[clothFaces+a.bodyFace].ids;
        float3 skin=target[ids.x]*a.bary.x+target[ids.y]*a.bary.y+target[ids.z]*a.bary.z;
        exposure=smoothstep(0,a.extent,length(x-skin));
    }
    float3 flow=air*exposure-velocity;
    float vn=dot(n,flow);
    float pressure=.60*h*abs(vn)/density;
    float3 wind=n*(vn*pressure/(1+pressure));
    float3 slip=flow-vn*n;
    wind+=slip*min(.3,h*drag*length(slip));
    float damping=1.9*sqrt(frequencySq)*a.follow;
    float3 drive=gravity-damping*(velocity-speed);
    float3 forecast=x + h * (velocity*decay + h*drive + wind + (1-gain)*motion);
    d.prediction=target[i]+(forecast-target[i])/(1+h*h*support(a));
    // Keep a folding sheet on its original side of the attachment.
    // The unilateral axial term lets the hem swing within a free cone.
    if(a.pin!=i && foldSupport>0)
    {
        float3 chord=d.prediction-target[a.pin];
        float rest=length(a.rest-node[a.pin].rest);
        float len=max(length(chord),1e-7);
        float gainFold=a.mobility*(1-exp(-h*sqrt(frequencySq)));
        float3 axis=target[i]-target[a.pin];
        axis*=rsqrt(max(1e-16,norm2(axis)));
        float along=dot(chord,axis);
        float preferred=foldSupport*rest;
        float3 outward=chord/len*max(0,preferred-len);
        float axial=max(0,foldSupport*preferred-along-dot(outward,axis));
        d.prediction+=gainFold*(outward+axis*axial);
    }
    if (fitting) d.prediction=x+(target[i]-d.target);
    d.targetSpeed = fitting ? 0 : speed;
    d.target = target[i];
    d.x = x;
    history[i] = d;
    float3 y = d.target + capped(d.prediction-d.target, travelRadius(a));
    p[i] = y;
    q[i] = y;
}

// A triangle is inserted at just one scale. Each interval fits into at
// most two grid cells, so an entry has a static index 8*face+corner.
// Swept boxes include the previous state and a contact margin.
uint bucket(int3 c, uint l)
{
    uint k = (uint(c.x)*73856093u) ^ (uint(c.y)*19349663u) ^ (uint(c.z)*83492791u) ^ (l*2654435761u);
    return (k ^ (k>>16)) & hashMask;
}
float3 pos(uint i)
{
    if (i < count) return p[i];
    return target[i];
}
float3 oldPos(uint i)
{
    if (i < count) return history[i].x;
    return transformPoint(lastBody[i-count],1);
}
[numthreads(128,1,1)]
void BuildGrid(uint j : SV_DispatchThreadID)
{
    if(j >= faceCount) return;
    if(j < clothFaces && !selfCollision()) return;
    uint3 t = face[j].ids;
    float3 a = pos(t.x), b = pos(t.y), c = pos(t.z);
    float3 u = oldPos(t.x), v = oldPos(t.y), w = oldPos(t.z);
    // A face can be queried by any point, including the thickest painted one.
    float margin = max(thickness,maxPaintThickness) + .012;
    float3 lo = min(min(a,b),min(c,min(min(u,v),w))) - margin;
    float3 hi = max(max(a,b),max(c,max(max(u,v),w))) + margin;
    float3 extent = hi-lo;
    float size = cellSize;
    uint level = 0;
    while(level < 6 && max(extent.x,max(extent.y,extent.z)) > size) { size *= 2; ++level; }
    // A final oversized cell holds unusually large collision triangles.
    int3 low = level == 6 ? 0 : int3(floor(lo/size));
    int3 high = level == 6 ? 0 : min(low+1,int3(floor(hi/size)));
    uint slot = j*8;
    for (int z=low.z;z<=high.z;++z)
    for (int y=low.y;y<=high.y;++y)
    for (int x=low.x;x<=high.x;++x)
    {
        uint before;
        InterlockedExchange(heads[bucket(int3(x,y,z),level)],slot,before);
        links[slot++] = before;
    }
}

// Returns the barycentrics of the closest point, including all boundary
// Voronoi regions. Degenerate faces are rejected by the caller.
float3 weights(float3 x, float3 a, float3 b, float3 c)
{
    float3 e=b-a, f=c-a, s=x-a;
    float d1=dot(e,s), d2=dot(f,s);
    if(d1<=0 && d2<=0) return float3(1,0,0);
    float d3=dot(e,s-e), d4=dot(f,s-e);
    if(d3>=0 && d4<=d3) return float3(0,1,0);
    float vc=d1*d4-d3*d2;
    if(vc<=0 && d1>=0 && d3<=0) { float v=d1/max(1e-16,d1-d3); return float3(1-v,v,0); }
    float d5=dot(e,s-f), d6=dot(f,s-f);
    if(d6>=0 && d5<=d6) return float3(0,0,1);
    float vb=d5*d2-d1*d6;
    if(vb<=0 && d2>=0 && d6<=0) { float w=d2/max(1e-16,d2-d6); return float3(1-w,0,w); }
    float va=d3*d6-d5*d4;
    if(va<=0 && d4>=d3 && d5>=d6)
    {
        float w=(d4-d3)/max(1e-16,d4-d3+d5-d6);
        return float3(0,1-w,w);
    }
    return float3(va,vb,vc)/max(1e-25,va+vb+vc);
}
struct Near { float d2; uint j; float3 bary; };
Near nearest(uint i,float3 x,uint j,Near best)
{
    uint3 tri=face[j].ids;
    if(any(tri==i)) return best;
    float3 a=pos(tri.x),b=pos(tri.y),c=pos(tri.z);
    float3 box=clamp(x,min(a,min(b,c)),max(a,max(b,c)));
    if(norm2(x-box)>best.d2 || norm2(cross(b-a,c-a))<1e-18) return best;
    float3 t=weights(x,a,b,c);
    float3 pt=a*t.x+b*t.y+c*t.z;
    float d=norm2(pt-x);
    if(maxPaintThickness>0 && j<clothFaces)
    {
        // Rank contacts by remaining clearance. Shift all scores by the
        // maximum gap so d stays a conservative squared box pruning radius.
        float gap=max(clearance(node[i]),faceClearance(tri));
        float score=sqrt(d)+(max(thickness,maxPaintThickness)-gap);
        d=score*score;
    }
    if(d>best.d2 || (d==best.d2 && j>=best.j)) return best;
    if(j<clothFaces && node[i].panel==node[tri.x].panel)
    {
        // Suppress neighbouring triangles along the material, not folds
        // that were distant in the pattern and approach during motion.
        float3 rest=node[i].rest;
        float radius=node[i].span*1.15;
        if(min(norm2(rest-node[tri.x].rest),min(norm2(rest-node[tri.y].rest),
            norm2(rest-node[tri.z].rest))) < radius*radius) return best;
    }
    best.j=j; best.bary=t; best.d2=d;
    return best;
}
// Keep one closest contact per material panel. Repeated grid entries
// and adjacent triangles on the same sheet must not use both slots.
void insertLayer(Near hit, inout Near first, inout Near second)
{
    if(hit.j==0xffffffff) return;
    if(first.j==0xffffffff) { first=hit; return; }
    bool closer=hit.d2<first.d2 || (hit.d2==first.d2 && hit.j<first.j);
    if(node[face[hit.j].ids.x].panel==node[face[first.j].ids.x].panel)
    {
        if(closer) first=hit;
    }
    else if(closer) { second=first; first=hit; }
    else second=hit;
}
// Bracket an outside-to-inside crossing in the moving triangle's frame.
// The closest triangle at the end of a step can be on the far side of a
// thin limb. Keep the first entry face and transport that contact to t=1.
void sweepFace(float3 start, float3 x, uint j, bool twoSided, inout Near hit)
{
    uint3 tri=face[j].ids;
    float3 a=pos(tri.x), b=pos(tri.y), c=pos(tri.z);
    float3 n=cross(b-a,c-a);
    float side=twoSided && dot(x-a,n)>0 ? -1 : 1;
    if(side*dot(x-a,n)>=0 || norm2(n)<1e-18) return;
    float3 u=oldPos(tri.x), v=oldPos(tri.y), w=oldPos(tri.z);
    if(any(max(x,start)<min(min(a,b),min(c,min(u,min(v,w))))) ||
       any(min(x,start)>max(max(a,b),max(c,max(u,max(v,w))))) ) return;
    float3 prior=cross(v-u,w-u);
    float initial=side*dot(start-u,prior);
    if(initial<0 || norm2(prior)<1e-18 || (twoSided && initial<=1e-6*length(prior))) return;
    float lo=0, hi=1;
    [unroll] for(uint k=0;k<7;++k)
    {
        float t=.5*(lo+hi);
        float3 corner=lerp(u,a,t);
        float3 normal=cross(lerp(v,b,t)-corner,lerp(w,c,t)-corner);
        if(side*dot(lerp(start,x,t)-corner,normal)<0) hi=t;
        else lo=t;
    }
    float t=.5*(lo+hi);
    if(t>hit.d2 || (t==hit.d2 && j>=hit.j)) return;
    float3 r=lerp(u,a,t), s=lerp(v,b,t), z=lerp(w,c,t), y=lerp(start,x,t);
    if(norm2(cross(s-r,z-r))<1e-18) return;
    float3 bary=weights(y,r,s,z);
    float3 closest=r*bary.x+s*bary.y+z*bary.z;
    // Allow just the uncertainty of the final time interval at a shared edge.
    float3 relative=x-start-((a-u)*bary.x+(b-v)*bary.y+(c-w)*bary.z);
    if(norm2(y-closest)>norm2(relative)*(hi-lo)*(hi-lo)+1e-12) return;
    hit.d2=t; hit.j=j; hit.bary=bary;
}
Plane surface(uint i, Near hit)
{
    Plane wall=(Plane)0;
    if(hit.j==0xffffffff) return wall;
    uint3 tri=face[hit.j].ids;
    float3 t=hit.bary;
    float3 a=pos(tri.x),b=pos(tri.y),c=pos(tri.z);
    float3 pt=a*t.x+b*t.y+c*t.z;
    float3 u=oldPos(tri.x),v=oldPos(tri.y),w=oldPos(tri.z);
    float3 prev=u*t.x+v*t.y+w*t.z;
    float3 r=node[tri.x].rest*t.x+node[tri.y].rest*t.y+node[tri.z].rest*t.z;
    float3 restDelta=node[i].rest-r;
    float3 n=normalize(cross(b-a,c-a));
    float gap=clearance(node[i]);
    if(hit.j<clothFaces && maxPaintThickness>0) gap=max(gap,faceClearance(tri));
    gap=min(gap,length(restDelta));
    if(hit.j<clothFaces)
    {
        // Preserve the previous side of the moving face. At an edge use
        // the radial normal so that an open slit remains free to slide.
        float3 oldDelta=history[i].x-prev;
        float3 delta=p[i]-pt;
        if(hit.d2>=0 && min(t.x,min(t.y,t.z))<.0001 && norm2(delta)>1e-15)
            n=normalize(delta)*(dot(delta,oldDelta)<0 ? -1 : 1);
        else if(dot(oldDelta,cross(v-u,w-u))<0) n=-n;
    }
    else
    {
        float3 restNormal=cross(node[tri.y].rest-node[tri.x].rest,node[tri.z].rest-node[tri.x].rest);
        if(dot(restDelta,restNormal)<0) gap=0;
    }
    wall.n=n;
    wall.move=pt-prev;
    // Body geometry is kinematic. A contact with it must carry all the
    // normal motion, even when the animated target is already inside.
    wall.offset=dot(pt,n)+gap;
    if(hit.j<clothFaces)
    {
        // A pinned layer can travel through the animated target. A true
        // crossing of a pinned face carries the particle. Free layers share the
        // correction during successive refreshes of the collision grid.
        float free=dot(t,float3(node[tri.x].mobility,node[tri.y].mobility,node[tri.z].mobility));
        if(free>0)
        {
            float bound=dot(p[i],n)+.42*node[i].span;
            float slack=node[i].panel==node[tri.x].panel ? 0 : .45*gap;
            bound=min(bound,dot(target[i],n)+slack);
            wall.offset=min(wall.offset,bound);
        }
    }
    return wall;
}
)GPU"
R"GPU(
// Advance in the particle's frame. The support plane of the segment at
// each closest point bounds how quickly either endpoint can close the gap.
// This handles rotating capsules and spheres without time-sampling fingers.
void touchContact(uint i,float3 start,float3 x,inout Pair walls)
{
    float3 lo=min(start,x), hi=max(start,x);
    float best=-.00025;
    [loop] for(uint j=0;j<touchCount;++j)
    {
        if(any(hi<touches[j].lo.xyz) || any(lo>touches[j].hi.xyz)) continue;
        TouchPose c=touches[j];
        float radius=c.a.w+clearance(node[i]);
        float3 va=c.a.xyz-c.oldA.xyz-(x-start);
        float3 vb=c.b.xyz-c.oldB.xyz-(x-start);
        float time=continuousBody() ? 0 : 1;
        [loop] for(uint k=0;k<10;++k)
        {
            float3 a=c.oldA.xyz-start+time*va;
            float3 b=c.oldB.xyz-start+time*vb;
            float3 axis=b-a;
            float s=saturate(-dot(a,axis)/max(1e-18,norm2(axis)));
            float3 delta=-(a+s*axis);
            float dist=length(delta);
            float3 n=dist>1e-7 ? delta/dist : lerp(va,vb,s);
            if(dist<=1e-7) n=norm2(n)>1e-14 ? normalize(n) : float3(0,1,0);
            if(dist<=radius+.00001 || time>=1)
            {
                // Carry the impact normal and material point to the end of
                // the step, even if it has crossed the entire diameter.
                float3 pt=lerp(c.a.xyz,c.b.xyz,s);
                float depth=radius-dot(x-pt,n);
                if(depth>best)
                {
                    best=depth;
                    walls.touch.n=n;
                    walls.touch.offset=dot(pt,n)+radius;
                    walls.touch.move=pt-lerp(c.oldA.xyz,c.oldB.xyz,s);
                    walls.touchFriction=sqrt(friction*c.b.w);
                }
                break;
            }
            float closeSpeed=max(dot(va,n),dot(vb,n));
            if(closeSpeed<=0) break;
            time=k==8 ? 1 : min(1,time+(dist-radius)/closeSpeed);
        }
    }
}

[numthreads(128,1,1)]
void FindContacts(uint i : SV_DispatchThreadID)
{
    if(i>=count) return;
    Pair walls=(Pair)0;
    if(node[i].mobility>0)
    {
        float3 x=p[i];
        Near body,cloth,entryFace,entryLayer,layer;
        float bodyRadius=clearance(node[i])+.012;
        body.d2=bodyRadius*bodyRadius;
        body.j=0xffffffff;
        body.bary=0;
        cloth=body;
        entryFace=body;
        entryFace.d2=1;
        entryLayer=entryFace;
        float3 start=history[i].x;
        // Swept face boxes have at least 12 mm padding on each side.
        // Cover the particle path too, including motion across hash cells.
        uint probes=continuousBody() ? min(64u,(uint)ceil(length(x-start)/.024)) : 0u;
        float selfRadius=max(thickness,maxPaintThickness)+.012;
        cloth.d2=selfRadius*selfRadius;
        layer=cloth;
        float size=cellSize;
        [loop] for(uint level=0;level<=6;++level)
        {
            int3 last=0;
            [loop] for(uint probe=0;probe<=probes;++probe)
            {
                float3 atProbe=lerp(x,start,float(probe)/max(1u,probes));
                int3 cell=level==6 ? 0 : int3(floor(atProbe/size));
                if(probe>0 && all(cell==last)) continue;
                last=cell;
                uint entry=heads[bucket(cell,level)];
                while(entry!=0xffffffff)
                {
                    uint j=entry/8;
                    if(j>=clothFaces)
                    {
                        if(probe==0) body=nearest(i,x,j,body);
                        if(continuousBody()) sweepFace(start,x,j,false,entryFace);
                    }
                    else
                    {
                        if(probe==0)
                        {
                            Near hit=nearest(i,x,j,layer);
                            if(hit.j!=layer.j) insertLayer(hit,cloth,layer);
                        }
                        if(continuousBody() && node[face[j].ids.x].panel!=node[i].panel)
                            sweepFace(start,x,j,true,entryLayer);
                    }
                    entry=links[entry];
                }
            }
            size*=2;
        }
        if(entryFace.j!=0xffffffff) body=entryFace;
        walls.body=surface(i,body);
        // A deep initial overlap can put the nearest face on the wrong
        // side. Transport the original contact patch through the pose.
        Node a=node[i];
        if(a.extent>0)
        {
            Near anchor;
            anchor.j=clothFaces+a.bodyFace;
            anchor.bary=a.bary;
            anchor.d2=0;
            uint3 f=face[anchor.j].ids;
            float3 u=pos(f.x), v=pos(f.y), w=pos(f.z);
            if(norm2(cross(v-u,w-u))>1e-18)
            {
                Plane guide=surface(i,anchor);
                float3 d=x-(u*a.bary.x+v*a.bary.y+w*a.bary.z);
                float tangent=length(d-guide.n*dot(d,guide.n));
                float weight=1-smoothstep(.5*a.extent,a.extent,tangent);
                float depth=(guide.offset-dot(x,guide.n))*weight;
                if(depth>max(0,walls.body.offset-dot(x,walls.body.n)))
                {
                    guide.offset=dot(x,guide.n)+depth;
                    walls.body=guide;
                }
            }
        }
        if(entryLayer.j!=0xffffffff)
        {
            // Rank the first crossing ahead of endpoint proximity.
            entryLayer.d2=-1;
            insertLayer(entryLayer,cloth,layer);
        }
        walls.cloth=surface(i,cloth);
        walls.layer=surface(i,layer);
        if(touchCount) touchContact(i,start,x,walls);
        // Reduce only the penetration present at prediction. Measure from
        // the same point at every contact refresh so the requested recovery
        // does not compound as the number of iterations increases.
        if(recovery>0 && recovery<1)
        {
            float3 predicted=target[i]+capped(history[i].prediction-target[i],travelRadius(a));
            walls.body.offset-=(1-recovery)*max(0,walls.body.offset-dot(predicted,walls.body.n));
            walls.layer.offset-=(1-recovery)*max(0,walls.layer.offset-dot(predicted,walls.layer.n));
            walls.cloth.offset-=(1-recovery)*max(0,walls.cloth.offset-dot(predicted,walls.cloth.n));
            walls.touch.offset-=(1-recovery)*max(0,walls.touch.offset-dot(predicted,walls.touch.n));
        }
    }
    contacts[i]=walls;
}
)GPU"
R"GPU(
// Symmetric local Gauss-Newton blocks. The off-diagonal vector is xy,yz,zx.
struct Block { float3 g, diag, off; };
void term(inout Block m, float3 v, float error, float k)
{
    m.g += (k*error)*v;
    m.diag += k*(v*v);
    m.off += k*(v*v.yzx);
}
float3 descent(Block m)
{
    // Cofactors of a positive definite 3 x 3 block.
    float3 d=m.diag.yzx*m.diag.zxy-m.off.yzx*m.off.yzx;
    float3 a=m.off.yzx*m.off.zxy-m.diag.zxy*m.off;
    float det=m.diag.x*d.x+m.off.x*a.x+m.off.z*a.z;
    if(!(det>1e-20)) return -m.g/m.diag;
    return -(d*m.g+a*m.g.yzx+a.zxy*m.g.zxy)/det;
}
float3 at(uint i, bool forward)
{
    if(forward) return p[i];
    return q[i];
}
void membrane(inout Block m,uint encoded,bool forward)
{
    Face f=face[encoded>>2];
    uint corner=encoded&3;
    float3 a=at(f.ids.x,forward);
    float3 u=at(f.ids.y,forward)-a,v=at(f.ids.z,forward)-a;
    float3 x=u*f.du.y+v*f.du.z;
    float3 y=u*f.dv.y+v*f.dv.z;
    float dx=f.du[corner],dy=f.dv[corner];
    float sx=max(1e-6,length(x)),sy=max(1e-6,length(y));
    term(m,(dx/sx)*x,sx-1,f.area*weft*(sx<1?buckling:1));
    term(m,(dy/sy)*y,sy-1,f.area*warp*(sy<1?buckling:1));
    term(m,dx*y+dy*x,dot(x,y),f.area*shear);
    // Project the geometric stiffness onto the positive cone. A pure
    // outer product misses transverse stiffness of tensioned yarns.
    float kx=weft*dx*dx*max(0,1-1/sx);
    float ky=warp*dy*dy*max(0,1-1/sy);
    float ks=max(0,2*shear*dx*dy*dot(x,y));
    m.diag+=f.area*(kx+ky+ks);
}
void dihedral(inout Block m,uint encoded,bool forward)
{
    Fold f=hinge[encoded>>2];
    uint corner=encoded&3;
    float3 a=at(f.ids.x,forward);
    float3 e=at(f.ids.y,forward)-a;
    float3 u=at(f.ids.z,forward)-a;
    float3 v=at(f.ids.w,forward)-a;
    float3 n=cross(e,u),b=cross(v,e);
    float nn=norm2(n),bb=norm2(b),ee=norm2(e);
    if(ee<1e-12 || min(nn,bb)<ee*1e-11) return;
    float l=sqrt(ee);
    float angle=atan2(dot(e,cross(n,b))/l,dot(n,b));
    float d=angle-f.angle;
    d-=6.283185307*round(.159154943*d);
    float3 g2=-l/nn*n,g3=-l/bb*b;
    float3 g1=-(dot(e,u)*g2+dot(e,v)*g3)/ee;
    float3 g=corner==0 ? -g1-g2-g3 : (corner==1 ? g1 : (corner==2 ? g2 : g3));
    float soft=buckling+(1-buckling)*saturate(.35/max(.35,abs(d)));
    term(m,g,d,bend*f.aspect*soft);
}

void contactTerm(inout Block m,float3 x,Plane wall,float k)
{
    float gap=dot(x,wall.n)-wall.offset;
    if(gap<0) term(m,wall.n,gap,k);
}
float3 truncate(Plane wall,float3 y,float blend)
{
    return y+wall.n*(blend*max(0,wall.offset-dot(y,wall.n)));
}
float3 projectWall(float3 shift,float3 center,float radius,Plane wall)
{
    // Project into the intersection of the travel ball and contact half
    // space. A radial clamp after a plane push would reintroduce penetration.
    float3 n=wall.n;
    float bound=wall.offset-dot(center,n);
    float along=dot(shift,n);
    if(along<bound)
    {
        float height=min(bound,radius);
        float tangent=sqrt(max(0,radius*radius-height*height));
        shift=height*n+capped(shift-along*n,tangent);
    }
    return shift;
}
float3 constrain(uint i,Node a,float3 y,Pair walls)
{
    y=truncate(walls.layer,y,.25);
    y=truncate(walls.cloth,y,.25);
    if(a.pin!=i)
    {
        float3 pin=target[a.pin];
        y=pin+capped(y-pin,a.leash);
    }
    y.y=max(y.y,floorY+clearance(a));
    float radius=travelRadius(a);
    float3 center=target[i];
    float3 shift=capped(y-center,radius);
    // Keep the anatomical support when a hand presses a skirt into a leg.
    if(touchCount) shift=projectWall(shift,center,radius,walls.touch);
    return center+projectWall(shift,center,radius,walls.body);
}

// Jacobi scheduling keeps the neighbour configuration immutable within a
// sweep. Each block is solved with a separate positive inertia contribution.
float3 update(uint i,bool forward)
{
    Node a=node[i];
    if(a.mobility<=0) return target[i];
    float3 x=at(i,forward);
    float mass=a.area*density;
    float inertia=mass*(1/(h*h)+support(a));
    Block m;
    m.g=inertia*(x-history[i].prediction);
    m.diag=inertia;
    m.off=0;
    for(uint j=a.begin;j<a.split;++j) membrane(m,ring[j],forward);
    for(uint l=a.split;l<a.end;++l) dihedral(m,ring[l],forward);
    Pair walls=contacts[i];
    if(recovery<=0) walls=(Pair)0;
    contactTerm(m,x,walls.body,inertia*40);
    if(touchCount) contactTerm(m,x,walls.touch,inertia*40);
    contactTerm(m,x,walls.layer,inertia*15);
    contactTerm(m,x,walls.cloth,inertia*15);
    float3 previous=at(i,!forward);
    float3 motion=x-previous;
    if(recovery>0)
    {
        // A partial projection is an imposed correction, not a free step.
        // Feeding it back as Jacobi momentum on the return sweep can add
        // another 43% of the correction to a point already on its plane.
        float3 n=walls.body.n;
        float imposed=max(0,walls.body.offset-dot(previous,n));
        motion-=n*min(imposed,max(0,dot(motion,n)));
        if(touchCount)
        {
            n=walls.touch.n;
            imposed=max(0,walls.touch.offset-dot(previous,n));
            motion-=n*min(imposed,max(0,dot(motion,n)));
        }
    }
    float3 dx=stepFraction*descent(m)+.43*motion;
    float3 y=x+capped(dx,a.span*.5);
    return constrain(i,a,y,walls);
}
[numthreads(128,1,1)]
void Forward(uint i : SV_DispatchThreadID)
{
    if(i<count) q[i]=update(i,true);
}
[numthreads(128,1,1)]
void Backward(uint i : SV_DispatchThreadID)
{
    if(i<count) p[i]=update(i,false);
}

bool slide(Plane wall,float3 x,float3 prediction,float mu,inout float3 v)
{
    float gap=dot(wall.n,x)-wall.offset;
    if(norm2(wall.n)<.5 || gap>.00025) return false;
    if(recovery<=0) return true; // Diagnostic contacts, no impulse or friction.
    float3 rel=v-wall.move/h;
    float vn=dot(rel,wall.n);
    float3 slip=rel-vn*wall.n;
    float approach=max(0,-vn);
    // Limit friction by the normal impulse actually resolved this step.
    // Unresolved depth at a hard leash must not glue cloth to a moving leg.
    float normalChange=max(approach,dot(x-prediction,wall.n)/h);
    v+=.24*approach*wall.n-capped(slip,mu*normalChange);
    return true;
}
[numthreads(128,1,1)]
void Commit(uint i : SV_DispatchThreadID)
{
    if(i>=count) return;
    History d=history[i];
    Node a=node[i];
    float3 x=p[i];
    float3 velocity=(x-d.x)/h;
    Result r=(Result)0;
    if(a.mobility>0)
    {
        Pair walls=contacts[i];
        if(slide(walls.layer,x,d.prediction,friction,velocity)) r.flags|=2;
        if(slide(walls.cloth,x,d.prediction,friction,velocity)) r.flags|=2;
        if(touchCount)
        {
            if(slide(walls.touch,x,d.prediction,walls.touchFriction,velocity)) r.flags|=1;
        }
        if(slide(walls.body,x,d.prediction,friction,velocity)) r.flags|=1;
        // Read only the converged position buffer here. Neighbours can
        // write their own history concurrently without any race.
        float3 areaNormal=0;
        for(uint j=a.begin;j<a.split;++j)
        {
            uint3 t=face[ring[j]>>2].ids;
            areaNormal+=cross(p[t.y]-p[t.x],p[t.z]-p[t.x]);
        }
        d.normal=areaNormal*rsqrt(max(1e-18,norm2(areaNormal)));
        if(x.y<=floorY+clearance(a)+.0001)
        {
            velocity.xz*=exp(-friction*50*h);
            velocity.y=max(velocity.y,0);
        }
    }
    d.velocity=fitting ? 0 : capped(velocity,6);
    d.x=x;
    history[i]=d;
    r.x=x;
    r.change=length(x-q[i]);
    results[i]=r;
}
)GPU"
