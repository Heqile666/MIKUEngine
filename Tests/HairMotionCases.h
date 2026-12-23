// Include after HairDrapeCases.h. Sample the actual rendered surface at 60 Hz.
// Only the rest mesh supplies geometric references. HairFlow separately
// checks equivalence with the input hair tracks physically removed.
void TestHairMotion(Fixture& f, const fs::path& file, const std::string& selected)
{
    using namespace RunContact;
    EntityRegistry map;
    std::string error;
    Check(LoadMap(f.content / "Scenes/HairStudy.map", map, &error, f.content), error);
    const SkeletalMeshComponent* body = nullptr;
    for (const auto id : map.GetEntities())
    {
        const auto* part = map.TryGet<SkeletalMeshComponent>(id);
        if (part && part->asset == f.key) { body = part; break; }
    }
    Check(body && body->secondaryMotion.enabled && body->secondaryMotion.hair.enabled &&
          body->secondaryMotion.hair.mode == MotionMode::Replace &&
          body->secondaryMotion.hairPhysics.solver == HairSolver::Hybrid &&
          body->secondaryMotion.hairPhysics.surfaceCollision, "Missing HairStudy live collision setup");

    const auto& mesh = f.Mesh();
    const auto& skin = *mesh.skin;
    const auto head = f.Index("head");
    enum Target : unsigned { Face, Scalp, Arms, Torso, OtherSkin, Dress, Train, Gold, Targets };
    const char* names[] = {"Face", "SkinHeadNeck", "SkinArms", "SkinTorso", "SkinOther",
                           "Dress", "DressTrain", "GoldLeaves"};
    std::vector<Target> region(skin.skeleton.bones.size(), OtherSkin);
    for (const auto j : skin.evaluationOrder)
    {
        const auto& b = skin.skeleton.bones[j];
        if (b.parent >= 0) { region[j] = region[b.parent]; }
        if (j == head || b.name.find("neck") == 0) { region[j] = Scalp; }
        else if (b.name.find("upperarm") == 0) { region[j] = Arms; }
        else if (b.name.find("spine") == 0) { region[j] = Torso; }
    }
    // Separate the closed-body depth test from open garment panels. Use the
    // same anatomical regions as HairContacts for the two-sided exit test.
    Surface anatomy{skin.referenceVertices, {}, {}}, targets{skin.referenceVertices, {}, {}};
    struct Sample
    {
        Index vertex, local;
        const char* layer;
        bool inset = false;
    };
    std::vector<Sample> samples;
    unsigned found = 0;
    for (size_t k = 0; k < mesh.sections.size(); ++k)
    {
        const auto& draw = mesh.sections[k];
        const auto& slot = mesh.info.slots.at(mesh.info.sectionSlots.at(k)).name;
        const bool hair = slot == "Hair" || slot == "Bangs";
        if (!hair && slot != "Face" && slot != "Skin" && slot != "Dress" &&
            slot != "DressTrain" && slot != "GoldLeaves") { continue; }
        for (Index v = draw.firstVertex; v + 2 < draw.firstVertex + draw.vertexCount; v += 3)
        {
            if (hair)
            {
                samples.push_back({v, (v - draw.firstVertex) / 3, slot == "Hair" ? "Hair" : "Bangs"});
                found |= slot == "Hair" ? 1u : 2u;
                continue;
            }
            float mass[Targets]{};
            for (Index i = v; i < v + 3; ++i)
            {
                const auto& w = skin.influences[i];
                for (int l = 0; l < 4; ++l)
                {
                    if (!(w.weights[l] > 0.f)) { continue; }
                    const auto j = w.joints[l];
                    mass[region[j]] += w.weights[l];
                }
            }
            const auto target = slot == "Face" ? Face : slot == "Dress" ? Dress : slot == "DressTrain" ? Train :
                                slot == "GoldLeaves" ? Gold :
                                Target(std::max_element(mass + Scalp, mass + Dress) - mass);
            const V center = targets.Get(v).Center();
            targets.faces.push_back({v, 1u << target, center});
            if (target < Dress)
            {
                const unsigned area = target <= Scalp ? HairContact::Head : target == Arms ? HairContact::Arm :
                                      target == Torso ? HairContact::Torso : HairContact::Other;
                anatomy.faces.push_back({v, 1u | (1u << area), center});
            }
            found |= 1u << (target + 2);
        }
    }
    constexpr unsigned required = 3u | (1u << (Face + 2)) | (1u << (Scalp + 2)) |
        (1u << (Torso + 2)) | (1u << (Arms + 2)) | (1u << (Dress + 2)) | (1u << (Train + 2)) | (1u << (Gold + 2));
    Check((found & required) == required, "Missing HairStudy draw surfaces");
    anatomy.Build(0, anatomy.faces.size());
    targets.Build(0, targets.faces.size());
    struct Contact { unsigned cuts, region; float depth; };
    const auto scan = [&](const Surface& draw, const Surface& skinDraw, std::vector<Contact>& hits) {
        // The render pose is immutable until all workers have returned.
        const size_t workers = std::clamp(std::thread::hardware_concurrency(), 1u, 8u);
        const auto task = [&](size_t lane) {
            for (size_t start = lane * 64; start < samples.size(); start += workers * 64)
            {
                for (auto i = start; i < (std::min)(start + 64, samples.size()); ++i)
                {
                    const auto v = samples[i].vertex;
                    const auto t = draw.Get(v);
                    Box b;
                    b.Add(t.a); b.Add(t.b); b.Add(t.c);
                    Hit hit;
                    hit.nearest2 = 0.f;
                    draw.Query(0, t, b, t.Center(), hit);
                    const auto inside = HairContact::Probe(skinDraw, v);
                    hits[i] = {hit.crossed, inside.region, inside.depth};
                }
            }
        };
        std::vector<std::thread> jobs;
        for (size_t lane = 1; lane < workers; ++lane) { jobs.emplace_back(task, lane); }
        task(0);
        for (auto& job : jobs) { job.join(); }
    };
    std::vector<Contact> bind(samples.size()), live(samples.size());
    scan(targets, anatomy, bind);

    // A shared edge occurs twice in the non-indexed draw. Keep both source
    // pairs and score the longer one in case a split seam deforms unevenly.
    struct Edge { Index face, a, b, id; float rest; };
    std::vector<Edge> edges;
    std::map<std::array<float,7>,Index> welded;
    for (Index j=0;j<samples.size();++j)
    {
        auto& s=samples[j];
        const auto& a=bind[j];
        s.inset=(a.cuts & 3u) || ((a.region & (1u << HairContact::Head)) && a.depth>0.f);
        for (Index k=0;k<3;++k)
        {
            const Index x=s.vertex+k,y=s.vertex+(k+1)%3;
            auto p=skin.referenceVertices[x].position,q=skin.referenceVertices[y].position;
            if (std::array<float,3>{p.x,p.y,p.z}>std::array<float,3>{q.x,q.y,q.z}) { std::swap(p,q); }
            const std::array<float,7> key{float(s.layer[0]),p.x,p.y,p.z,q.x,q.y,q.z};
            const auto id=welded.emplace(key,Index(welded.size())).first->second;
            edges.push_back({j,x,y,id,glm::distance(p,q)*1000.f});
        }
    }
    // Measure distal and side motion without matching any keyed trajectory.
    const auto tips=HairTipSamples(mesh,head);
    std::vector<Index> sides;
    std::set<std::array<float,3>> seen;
    for (const auto& s:samples)
    {
        if (s.layer[0]!='H') { continue; }
        for (Index v=s.vertex;v<s.vertex+3;++v)
        {
            const auto& w=skin.influences[v];
            float sideWeight=0.f;
            for (int k=0;k<4;++k)
            {
                if (!(w.weights[k]>0.f)) { continue; }
                const auto& name=skin.skeleton.bones[w.joints[k]].name;
                if (name.find("dyn_hair")==0 && name.find("_s")!=std::string::npos &&
                    name.find("_b")==std::string::npos) { sideWeight+=w.weights[k]; }
            }
            const auto p=skin.referenceVertices[v].position;
            if (sideWeight>=.5f && seen.insert({p.x,p.y,p.z}).second) { sides.push_back(v); }
        }
    }
    Check(!sides.empty(),"Missing side hair");
    // ConfigureHairProbe also changes garment, quality and tissue defaults.
    // Copy only the two tuning groups so the rest stays identical to the map.
    auto settings=body->secondaryMotion;
    auto overrides=settings;
    ConfigureHairProbe(overrides,HairSolver::Hybrid,file);
    settings.hair=overrides.hair;
    settings.hairPhysics=overrides.hairPhysics;
    const auto sidecar=[&](const char* suffix) { auto p=file; p.replace_extension(); p+=suffix; return p; };
    std::ofstream out(file),hits(sidecar("-hits.csv")),strains(sidecar("-edges.csv"));
    Check(bool(out) && bool(hits) && bool(strains),"Cannot open HairMotion CSVs");
    std::ofstream bones(sidecar("-bones.csv"));
    Check(bool(bones),"Cannot open HairMotion bone trace");
    HairBoneHeader(bones);
    out<<"clip,frame,cycle,time_s,startup,tracks,chains,blend,free_cuts,inset_cuts,free_deep,inset_deep,"
         "free_depth_mm,unique_edges,failed_edges,max_extra_mm,rest_mm,length_mm,ratio,part,face,vertex_a,vertex_b,"
         "tip_step_mm,tip_second_mm,tip_peak_mm,tip_reversed,tip_moving,"
         "side_step_mm,side_second_mm,side_peak_mm,side_reversed,side_moving\n";
    hits<<"clip,frame,startup,part,face,inset,target,bind_crossing,depth_mm,bind_depth_mm,exempt,kind\n";
    strains<<"clip,frame,startup,part,face,inset,edge_id,vertex_a,vertex_b,rest_mm,length_mm,extra_mm,ratio\n";
    struct Action { const char* name; const char* clip; int cycles; bool loop; };
    const Action actions[]={
        {"Run","Run",2,true},{"Walk","Walk",2,true},{"Attack","Attack",1,false},
        {"Start180","Library/Explore/Move/AN_Ashley_N_M_RunStart180_L",1,false},
        {"Stop","Library/Explore/Move/AN_Ashley_N_M_RunStop_F_LU",1,false},
        {"Idle","Idle",1,true},{"JumpStudy","JumpStudy",1,false}
    };
    bool ran=false,failed=false;
    auto& world=f.world;
    auto local=skin.referenceVertices;
    for (const auto& action:actions)
    {
        if (!selected.empty() && selected!=action.name) { continue; }
        ran=true;
        const auto clip=f.LoadClip(std::string("Characters/Cinderella/Animations/")+action.clip);
        const auto actor=f.Add(clip,true);
        f.Rig(actor).secondaryMotion=settings;
        f.Rig(actor).animationLoop=action.loop;
        const auto status=world.GetHairStatus(actor);
        const auto* animation=world.GetBoundAnimation(actor);
        Check(animation && status.ready && status.chains && status.cache.empty(),"Inactive live Hybrid Replace");
        // Count replaced bone names only. JumpStudy has no input hair tracks.
        SecondaryMotionBinding binding;
        SecondaryMotionDebug info;
        binding.Load(mesh,settings,clip,animation,info);
        std::set<std::string> removed;
        for (auto j:binding.hairReplaced) { removed.insert(mesh.info.boneNames.at(j)); }
        AnimationClip input;
        Check(input.Load(f.content/clip,&error),error);
        size_t tracks=0;
        for (const auto& track:input.tracks) { if (removed.count(track.bone)) { ++tracks; } }
        Check(tracks==status.replacedTracks && (tracks || clip=="Characters/Cinderella/Animations/JumpStudy.anim"),
              "Unexpected number of replaced hair tracks for "+clip);
        const int period=int(std::lround(animation->Duration()*60.f));
        Check(period>6,"Missing animation duration");
        struct Summary { unsigned cuts=0,deep=0,stretched=0,insetCuts=0,insetDeep=0; };
        Summary stages[2]{};
        HairDrape::Trace tipMotion,sideMotion;
        std::vector<const Edge*> failedEdges(welded.size());
        std::vector<float> lengths(welded.size());
        float worst=-1.f;
        Edge worstEdge{};
        int worstFrame=0;
        for (int frame=1;frame<=period*action.cycles;++frame)
        {
            Tick(world, 1);
            const auto pose = world.GetSkeletonPose(actor);
            Check(pose.vertices && pose.vertices->size() == skin.referenceVertices.size(), "Missing HairStudy pose");
            Surface draw{*pose.vertices, targets.faces, targets.nodes};
            // World axes rotate through open scalp seams as the head turns.
            // Keep the paired depth rays aligned with the bind head, while
            // testing the actual triangle crossings in the original draw.
            Check(pose.modelTransforms!=nullptr,"Missing head pose");
            const auto toBind=skin.referenceGlobals[head]*glm::inverse(pose.modelTransforms->at(head));
            TraceHairBones(bones,action.name,frame,binding.rig,skin,*pose.modelTransforms,toBind);
            for (size_t v=0;v<local.size();++v)
            {
                const auto& src=pose.vertices->at(v);
                local[v].position=V(toBind*glm::vec4(src.position,1.f));
                local[v].normal=glm::mat3(toBind)*src.normal;
            }
            Surface skinDraw{local, anatomy.faces, anatomy.nodes};
            HairContact::Refit(draw);
            HairContact::Refit(skinDraw);
            scan(draw, skinDraw, live);
            const auto seconds = world.GetAnimationTime(actor);
            const auto& debug=Debug(world,actor);
            const bool startup=frame<=6;
            auto& total=stages[startup ? 0 : 1];
            Summary m{};
            float depth=0.f;
            for (Index j=0;j<samples.size();++j)
            {
                const auto& a=bind[j];
                const auto& b=live[j];
                if (!b.cuts && b.depth<=3.f) { continue; }
                const auto& s=samples[j];
                const auto row=[&](const char* target,bool old,bool exempt,const char* kind) {
                    hits<<action.name<<','<<frame<<','<<startup<<','<<s.layer<<','<<s.local<<','<<s.inset<<','
                        <<target<<','<<old<<','<<b.depth<<','<<a.depth<<','<<exempt<<','<<kind<<'\n';
                };
                for (unsigned r=0;r<Targets;++r)
                {
                    if (!(b.cuts & (1u<<r))) { continue; }
                    const bool exempt=s.inset && r<=Scalp;
                    ++(exempt ? m.insetCuts : m.cuts);
                    row(names[r],(a.cuts & (1u<<r))!=0,exempt,"cut");
                }
                if (b.depth>3.f)
                {
                    const bool exempt=s.inset && (b.region & (1u<<HairContact::Head));
                    ++(exempt ? m.insetDeep : m.deep);
                    if (!exempt) { depth=(std::max)(depth,b.depth); }
                    for (int r=1;r<HairContact::Regions;++r)
                    {
                        if (b.region & (1u<<r)) { row(HairContact::regionName[r],false,exempt,"deep"); }
                    }
                }
            }
            std::fill(failedEdges.begin(),failedEdges.end(),nullptr);
            float extra=-1.f;
            Edge peak{};
            for (const auto& e:edges)
            {
                const float length=1000.f*glm::distance(draw.vertices[e.a].position,draw.vertices[e.b].position);
                if (!std::isfinite(length)) { throw std::runtime_error("Non-finite hair edge"); }
                const float add=length-e.rest;
                if (add>10.f && length>1.5f*e.rest && (!failedEdges[e.id] || lengths[e.id]<length))
                {
                    failedEdges[e.id]=&e;
                    lengths[e.id]=length;
                }
                if (add>extra) { extra=add; peak=e; }
            }
            for (const auto* e:failedEdges)
            {
                if (!e) { continue; }
                ++m.stretched;
                const auto& s=samples[e->face];
                const float length=lengths[e->id];
                strains<<action.name<<','<<frame<<','<<startup<<','<<s.layer<<','<<s.local<<','<<s.inset<<','
                       <<e->id<<','<<e->a<<','<<e->b<<','<<e->rest<<','<<length<<','<<length-e->rest<<','
                       <<(e->rest>0.f ? length/e->rest : -1.f)<<'\n';
            }
            if (extra>worst) { worst=extra; worstFrame=frame; worstEdge=peak; }
            total.cuts+=m.cuts; total.deep+=m.deep; total.stretched+=m.stretched;
            total.insetCuts+=m.insetCuts; total.insetDeep+=m.insetDeep;
            const auto& s=samples[peak.face];
            out<<action.name<<','<<frame<<','<<(frame-1)/period+1<<','<<seconds<<','<<startup<<','
               <<status.replacedTracks<<','<<debug.simulatedChains<<','<<debug.blend<<','
               <<m.cuts<<','<<m.insetCuts<<','<<m.deep<<','<<m.insetDeep<<','<<depth<<','<<welded.size()<<','
               <<m.stretched<<','<<extra<<','<<peak.rest<<','<<peak.rest+extra<<','
               <<(peak.rest>0.f ? 1.f+extra/peak.rest : -1.f)<<','<<s.layer<<','<<s.local<<','
               <<peak.a<<','<<peak.b;
            const auto appendMotion=[&](HairDrape::Trace& trace,const std::vector<Index>& points) {
                HairDrape::Stats stats;
                trace.Sample(pose,head,points,frame,stats);
                out<<','<<stats.step<<','<<stats.second<<','<<stats.peak
                   <<','<<stats.turns.reversed<<','<<stats.turns.moving;
            };
            appendMotion(tipMotion,tips);
            appendMotion(sideMotion,sides);
            out<<'\n';
        }
        const auto& s=samples[worstEdge.face];
        report<<action.name<<" tracks "<<status.replacedTracks<<" worst edge +"<<worst<<" mm (rest "
              <<worstEdge.rest<<") frame "<<worstFrame<<' '<<s.layer<<' '<<s.local
              <<" vertices "<<worstEdge.a<<' '<<worstEdge.b<<'\n';
        for (int k=0;k<2;++k)
        {
            const auto& m=stages[k];
            report<<(k ? "live" : "first 100 ms")<<" free cuts "<<m.cuts<<" deep "<<m.deep
                  <<" inset cuts "<<m.insetCuts<<" deep "<<m.insetDeep<<" stretched "<<m.stretched<<'\n';
            failed|=m.cuts || m.deep || m.stretched;
        }
        report<<"Head-local tip motion"; tipMotion.ReportSwing();
        report<<"\nHead-local side motion"; sideMotion.ReportTurns(sideMotion.turns.size());
        report<<'\n';
        out.flush(); hits.flush(); strains.flush(); bones.flush();
        Check(bool(bones),"Cannot write HairMotion bone trace");
        Check(bool(out) && bool(hits) && bool(strains),"Cannot write HairMotion CSVs");
        Check(world.GetEntityRegistry().DestroyEntity(actor),"Cannot remove HairMotion actor");
    }
    Check(ran,"Expected Run, Walk, Attack, Start180, Stop, Idle or JumpStudy");
    Check(!failed,"HairMotion exposed crossings, depth >3 mm or stretch >10 mm and >1.5x rest");
}
