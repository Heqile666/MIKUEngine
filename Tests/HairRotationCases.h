// Bone transforms only. Nothing below skins vertices or resolves hair panels.
void HairBoneHeader(std::ostream& out)
{
    out<<"clip,frame,chain,bone,parent,name,x_mm,y_mm,z_mm,rest_mm,length_mm,angle_deg,px_mm,py_mm,pz_mm,fx_mm,fy_mm,fz_mm\n";
}

float TraceHairBones(std::ostream& out,const char* clip,int frame,const MotionRig& rig,
                     const MeshSkinning& skin,const Pose& globals,const glm::mat4& axes,int head=-1)
{
    using V=glm::vec3;
    float worst=0.f;
    const auto emit=[&](int strand,size_t j) {
        const auto& bone=skin.skeleton.bones.at(j);
        if (bone.parent<0) { return; }
        const auto& parent=globals.at(bone.parent);
        const V p=1000.f*V(axes*globals.at(j)[3]);
        const V base=1000.f*V(axes*parent[3]);
        const auto rotation=glm::inverse(parent*bone.localBind)*globals.at(j);
        const auto q=glm::normalize(glm::quat_cast(glm::mat3(rotation)));
        const float angle=glm::degrees(2.f*std::atan2(glm::length(V(q.x,q.y,q.z)),std::abs(q.w)));
        const float rest=1000.f*glm::distance(V(skin.referenceGlobals[j][3]),V(skin.referenceGlobals[bone.parent][3]));
        const float length=glm::distance(base,p);
        Check(std::isfinite(angle+length),"Invalid hair bone transform");
        worst=(std::max)(worst,std::abs(length-rest));
        out<<clip<<','<<frame<<','<<strand<<','<<j<<','<<bone.parent<<','<<bone.name
           <<','<<p.x<<','<<p.y<<','<<p.z<<','<<rest<<','<<length<<','<<angle
           <<','<<base.x<<','<<base.y<<','<<base.z;
        if (strand<0)
        {
            const V forward=p+100.f*glm::normalize(V(axes*globals[j][2]));
            out<<','<<forward.x<<','<<forward.y<<','<<forward.z;
        }
        else { out<<",,,"; }
        out<<'\n';
    };
    if (head>=0) { emit(-1,head); }
    for (size_t strand=0;strand<rig.chains.size();++strand)
    { for (auto j:rig.chains[strand].joints) { emit(int(strand),j); } }
    return worst;
}

void TestHairRotation(Fixture& f,const fs::path& file)
{
    using V=glm::vec3;
    EntityRegistry scene;
    std::string error;
    Check(LoadMap(f.content / "Scenes/HairStudy.map",scene,&error,f.content),error);
    const SkeletalMeshComponent* body=nullptr;
    for (const auto id:scene.GetEntities())
    {
        const auto* m=scene.TryGet<SkeletalMeshComponent>(id);
        if (m && m->asset==f.key) { body=m; break; }
    }
    Check(body && body->secondaryMotion.hairPhysics.solver==HairSolver::Hybrid,"Missing study settings");
    const auto& mesh=f.Mesh();
    const auto& skin=*mesh.skin;
    auto settings=body->secondaryMotion;
    settings.hairPhysics.surfaceCollision=false;
    SecondaryMotionBinding binding;
    SecondaryMotionDebug info;
    binding.Load(mesh,settings,{},nullptr,info);
    const auto& rig=binding.rig;
    const auto head=f.Index("head");
    // These two junctions used to be treated as leaves in the generated
    // guide set. Measure their outgoing direction in their own parent frame.
    // Also check the common nape pivot and the next two branches. Lower
    // junctions can swing while this entire upper section moves rigidly.
    const std::array<size_t,5> pivots{f.Index("dyn_hair9_02_b"),f.Index("dyn_hair4_02_b"),
        f.Index("dyn_hair1_02_m"),f.Index("dyn_hair1_04_m"),f.Index("dyn_hair1_03_m")};
    const std::array<size_t,5> children{f.Index("dyn_hair9_03_b"),f.Index("dyn_hair4_03_b"),
        f.Index("dyn_hair1_04_m"),f.Index("dyn_hair9_01_b"),f.Index("dyn_hair4_01_b")};
    for (size_t i=0;i<pivots.size();++i)
    {
        Check(skin.skeleton.bones[children[i]].parent==int(pivots[i]),"Hair fork fixture changed");
        const auto owners=std::count_if(rig.chains.begin(),rig.chains.end(),[&](const MotionChain& c) {
            const auto end=c.joints.begin()+c.Driven();
            return std::find(c.joints.begin(),end,pivots[i])!=end;
        });
        Check(owners==1,"Branch pivot should have exactly one active controller");
    }
    const auto root=f.Index("dyn_hair7_01_b"),tip=f.Index("dyn_hair7_09_b__strand03");
    std::ofstream summary(file);
    summary<<"clip,frame,input_deg,tip_x_mm,tip_y_mm,tip_z_mm,tip_from_rest_mm,tip_step_mm,max_length_error_mm\n";
    for (const auto label:{"HeadYaw","HeadTilt","Pluck"})
    {
        const bool pluck=std::string(label)=="Pluck";
        const bool yaw=std::string(label)=="HeadYaw";
        const size_t pivot=pluck ? root : head;
        const V axis=glm::normalize(glm::inverse(glm::mat3(skin.referenceGlobals[pivot]))*
                                   (pluck ? V(0,0,1) : yaw ? V(0,1,0) : V(1,0,0)));
        HairPlayer player;
        player.Bind(rig,skin,settings.hairPhysics,nullptr,{},binding.hairReplaced,{},false);
        const auto status=player.Status();
        Check(status.ready && !status.replacedTracks && status.chains,"No live guides for rotation");
        auto path=file;
        path.replace_extension();
        path+=std::string("-")+label+"-bones.csv";
        std::ofstream bones(path);
        HairBoneHeader(bones);
        Pose input,solved;
        std::vector<BonePose> local(skin.skeleton.bones.size()),offsets;
        V start(0),previous(0);
        float worst=0.f,peak=0.f,last=0.f;
        // A translating rigid lock can show a large tip excursion while
        // every inter-segment angle stays fixed. Check both separately.
        const auto joints=std::find_if(rig.chains.begin(),rig.chains.end(),[&](const MotionChain& c) {
            return !c.joints.empty() && c.joints.front()==root;
        });
        Check(joints!=rig.chains.end() && joints->joints.size()>=4 && joints->joints.back()==tip,
              "Missing pluck test chain");
        const auto& chain=joints->joints;
        std::vector<float> baseline(chain.size());
        float flex=0.f,releaseStep=0.f;
        std::array<V,pivots.size()> restDirection{};
        std::array<float,pivots.size()> forkBend{};
        // Settle under gravity first. Drive ONE bone, with no input clip.
        // 0.25 s rest, 0.4 s turn, hold, then return or flick free.
        for (int tick=-360;tick<=360;++tick)
        {
            const float frame=.5f*tick;
            const float drive=glm::smoothstep(15.f,39.f,frame)-glm::smoothstep(63.f,pluck ? 66.f : 87.f,frame);
            const float angle=drive*(pluck ? 18.f : yaw ? 45.f : 30.f);
            local[pivot].rotation=glm::angleAxis(glm::radians(angle),axis);
            skin.ComputeGlobals(local,input);
            offsets.assign(local.size(),BonePose{});
            player.Step(rig,skin,input,glm::mat4(1.f),tick==-360 ? 0.f : 1.f/120.f,status.chains,offsets,nullptr);
            if (tick<=0 || tick%2) { continue; }
            auto display=local;
            for (const auto& c:rig.chains) for (size_t k=0;k<c.Driven();++k)
            {
                const auto j=c.joints[k];
                display[j].rotation=glm::normalize(display[j].rotation*offsets[j].rotation);
            }
            skin.ComputeGlobals(display,solved);
            const float lengthError=TraceHairBones(bones,label,tick/2,rig,skin,solved,glm::mat4(1.f),int(head));
            const V p=1000.f*V(solved.at(tip)[3]);
            if (tick==2) { start=previous=p; }
            last=glm::distance(p,start);
            if (!pluck && !yaw && frame>=15.f)
            {
                for (size_t i=0;i<pivots.size();++i)
                {
                    const auto parent=skin.skeleton.bones[pivots[i]].parent;
                    const V span=V(solved[children[i]][3]-solved[pivots[i]][3]);
                    const V u=glm::normalize(glm::inverse(glm::mat3(solved.at(parent)))*span);
                    if (frame==15.f) { restDirection[i]=u; }
                    const V v=restDirection[i];
                    const float turn=glm::degrees(std::atan2(glm::length(glm::cross(u,v)),glm::dot(u,v)));
                    forkBend[i]=(std::max)(forkBend[i],turn);
                }
            }
            if (pluck && frame>=15.f)
            {
                if (frame>63.f && frame<=66.f)
                { releaseStep=(std::max)(releaseStep,glm::distance(p,previous)); }
                float sum=0.f;
                const size_t first=chain.size()/2;
                for (size_t i=first;i+1<chain.size();++i)
                {
                    const V a=V(solved[chain[i-1]][3]),b=V(solved[chain[i]][3]),c=V(solved[chain[i+1]][3]);
                    const V u=glm::normalize(b-a),v=glm::normalize(c-b);
                    const float angle=glm::degrees(std::atan2(glm::length(glm::cross(u,v)),glm::dot(u,v)));
                    if (frame==15.f) { baseline[i]=angle; }
                    sum+=(angle-baseline[i])*(angle-baseline[i]);
                }
                flex=(std::max)(flex,std::sqrt(sum/float(chain.size()-first-1)));
            }
            summary<<label<<','<<tick/2<<','<<angle<<','<<p.x<<','<<p.y<<','<<p.z<<','<<last<<','
                   <<glm::distance(p,previous)<<','<<lengthError<<'\n';
            worst=(std::max)(worst,lengthError);
            peak=(std::max)(peak,last);
            previous=p;
        }
        report<<label<<" chains "<<status.chains<<", joints "<<status.joints<<", max length error mm "<<worst
              <<", peak tip travel mm "<<peak<<", final offset mm "<<last<<'\n';
        if (!pluck && !yaw)
        {
            report<<"Parent-relative fork excursions (deg) "<<forkBend[0]<<", "<<forkBend[1]<<'\n';
            report<<"Parent-relative nape and upper branches (deg) "<<forkBend[2]<<", "<<forkBend[3]<<", "<<forkBend[4]<<'\n';
            Check(forkBend[2]>8.f && forkBend[3]>5.f && forkBend[4]>5.f,"Rigid upper hair guides");
            Check(forkBend[0]>1.f && forkBend[1]>1.f,"Back-hair branch is rotating rigidly with its parent");
        }
        if (pluck)
        {
            report<<"Distal bend RMS peak deg "<<flex<<", release peak mm/frame "<<releaseStep<<'\n';
            Check(flex>1.f && releaseStep<10.f && last<10.f,"Rigid lock, release snap or failure to settle");
        }
        Check(bool(bones) && bool(summary) && worst<.1f && peak>1.f,"Missing rotation response or invalid bone length");
    }
}
