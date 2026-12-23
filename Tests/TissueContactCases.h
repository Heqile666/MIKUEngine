#include "BilateralContactCases.h"

// The capsule translates along its own axis, so its normal envelope at the
// centre stays fixed. Only friction can distinguish the two directions.
void TestTissueContact(Fixture& f, const fs::path& output)
{
    TestBilateralContacts(f);
    const auto& mesh = f.Mesh();
    const auto& skin = *mesh.skin;
    SkeletalMeshComponent component;
    auto& settings = component.secondaryMotion;
    settings.enabled = settings.fittedTissue = true;
    settings.asset = "Characters/Cinderella/Cinderella-Skeletal.secondarymotion";
    settings.hair.enabled = settings.skirt.enabled = settings.train.enabled = settings.thigh.enabled = false;
    settings.chest.mode = MotionMode::Replace;
    settings.chest.limits = glm::vec3(.033f,.016f,.021f);
    std::ofstream csv(output);
    csv << "solver,side,friction,direction,frame,indent_mm,drag_mm,dress_mm,normal_step_mm,drag_step_mm,volume_error\n";
    for (auto solver : {MotionSolver::VBD, MotionSolver::XPBD})
    {
        settings.solver = solver;
        SecondaryMotionBinding binding;
        SecondaryMotionDebug dbg;
        binding.Load(mesh,settings,"",nullptr,dbg);
        auto& rig = binding.rig;
        Check(!rig.touches.empty() && binding.attachments.size()==2, "Missing hand or prop contacts");
        for (const auto& [asset,prop] : binding.attachments)
        {
            const auto palm=f.Index(asset.find("-Left-")!=std::string::npos ? "hand_l" : "hand_r");
            Check(!prop.visible && prop.touches.size()==2 && prop.touches[0].shape.a==palm &&
                  prop.touches[1].shape.a==palm, "Unbound prop or wrong attachment");
        }
        for (const auto* name : {"hand_l","hand_r","lowerarm_l","lowerarm_r","thumb_02_l","thumb_02_r",
                                 "index_02_l","index_02_r","pinky_02_l","pinky_02_r"})
        {
            Check(std::any_of(rig.touches.begin(),rig.touches.end(),[&](const auto& c) {
                return c.shape.a==f.Index(name); }),std::string("No contact on ")+name);
        }
        // Compare the detached panel with the same tissue and skin wrap,
        // including the response after the moving contact has disappeared.
        if (solver == MotionSolver::VBD)
        {
            auto cfg = settings;
            cfg.garment = GarmentMode::Realtime;
            SectionPhysicsProfile profile;
            SecondaryMotionBinding realtime;
            realtime.Load(mesh,cfg,"",nullptr,dbg);
            profile = realtime.profile;
            Check(profile.fittedPanel.size() >= 2, "Missing cloth or trim binding");
            const auto panel = profile.fittedPanel.front();
            auto boundRig = rig;
            const auto palm = static_cast<std::uint32_t>(f.Index("hand_l"));
            boundRig.touches = {{{palm,palm,{-.04f,0,0},{.04f,0,0},.018f,0},.4f,0.f}};
            auto controlRig = boundRig;
            FittedTissue live, wrap;
            live.Bind(mesh,cfg,UINT32_MAX,boundRig,dbg,&profile);
            profile.fittedPanel.clear();
            wrap.Bind(mesh,cfg,UINT32_MAX,controlRig,dbg,&profile);
            SkeletalMeshComponent actor;
            actor.secondaryMotion = cfg;
            auto globals = skin.referenceGlobals;
            auto first = std::make_unique<SkeletalMeshPose>();
            auto second = std::make_unique<SkeletalMeshPose>();
            std::vector<std::uint32_t> dirty;
            float peak = 0.f, recovery = 0.f;
            for (int i=0; i<=204; ++i)
            {
                const float press = glm::clamp((std::min)(float(i),64.f-i)/16.f,0.f,1.f);
                globals[palm] = glm::translate(glm::mat4(1.f),glm::vec3(.044f,1.348f,.19f-.046f*press));
                for (const auto* target : {&boundRig,&controlRig})
                {
                    const bool enabled = target == &boundRig;
                    auto& source = enabled ? live : wrap;
                    source.Step(globals,glm::mat4(1.f),i ? 1.f/120.f : 0.f,*target,nullptr);
                    if (i != 40 && i != 204) { continue; }
                    auto& pose = enabled ? *first : *second;
                    pose.vertices = skin.referenceVertices;
                    dirty.clear();
                    source.Apply(pose,1.f,dirty,actor,UINT32_MAX);
                }
                if (i != 40 && i != 204) { continue; }
                float& maxSlip = i == 40 ? peak : recovery;
                for (const auto& range : panel.ranges)
                for (unsigned k=3*range.first; k<3*range.second; ++k)
                {
                    const auto v = mesh.sections[panel.surface].firstVertex+k;
                    const float slip = glm::distance(first->vertices.at(v).position,second->vertices.at(v).position);
                    Check(std::isfinite(slip) && slip<=2.f*profile.material.thickness+.00001f,
                          "Unbounded relative cloth motion");
                    maxSlip = (std::max)(maxSlip,slip);
                }
            }
            report << "Panel peak/release mm " << peak*1000.f << "/" << recovery*1000.f << '\n';
            Check(peak>.0001f && recovery<.00025f,"Missing panel slip or elastic recovery");
        }
        FittedTissue tissue;
        tissue.Bind(mesh,settings,UINT32_MAX,rig,dbg,&binding.profile);
        Check(tissue.Active() && rig.springs.empty(),"Missing fitted chest material");
        auto pose = std::make_unique<SkeletalMeshPose>();
        pose->vertices = skin.referenceVertices;
        std::vector<std::uint32_t> dirty;
        auto globals = skin.referenceGlobals;
        const auto measure = [&](const char* section, glm::vec3 at, float radius) {
            const auto slot = mesh.info.FindSlot(section);
            Check(slot.has_value(),"Missing contact surface");
            const auto& ids = mesh.info.sectionSlots;
            const auto& group = mesh.sections.at(std::find(ids.begin(),ids.end(),*slot)-ids.begin());
            glm::vec3 sum(0);
            unsigned count = 0;
            for (auto j=group.firstVertex; j<group.firstVertex+group.vertexCount; ++j)
            {
                const auto p = skin.referenceVertices[j].position;
                if (glm::distance(p,at)>radius) { continue; }
                sum += pose->vertices[j].position-p;
                ++count;
            }
            Check(count>0,"No surface points near the contact");
            return 1000.f*sum/float(count);
        };
        // Drive the anchors inward without an arm. Applying the resulting
        // field to the reference pose isolates the reaction from FK motion.
        const auto squeeze = [&](float distance) {
            auto isolated = rig;
            isolated.touches.clear();
            isolated.colliders.clear();
            glm::vec2 held(0), released(0);
            unsigned contacts = 0;
            for (int frame=0; frame<=216; ++frame)
            {
                const float load = distance*glm::clamp((std::min)(float(frame),88.f-frame)/24.f,0.f,1.f);
                for (auto name : {"chest_1_l","chest_2_l","chest_1_r","chest_2_r"})
                {
                    const auto j = f.Index(name);
                    globals[j] = skin.referenceGlobals[j];
                    globals[j][3].x += globals[j][3].x>0.f ? -load : load;
                }
                dbg.points.clear();
                dbg.tissueTets = 0;
                tissue.Step(globals,glm::mat4(1.f),frame ? 1.f/120.f : 0.f,isolated,&dbg);
                if (!frame) { continue; }
                Check(dbg.points.size()==2 && dbg.tissueTets==576,"Paired pressure reset a tissue patch");
                if (frame>=48 && frame<=64) { contacts += dbg.tissuePairContacts; }
                if (frame!=64 && frame!=216) { continue; }
                pose->vertices = skin.referenceVertices;
                dirty.clear();
                tissue.Apply(*pose,1.f,dirty,component,UINT32_MAX);
                auto& delta = frame==64 ? held : released;
                delta.x =  measure("Skin",{ .004f,1.350f,.110f},.0038f).x;
                delta.y = -measure("Skin",{-.004f,1.350f,.110f},.0038f).x;
            }
            report << "pair solver=" << int(solver) << " load=" << distance << " contacts=" << contacts
                   << " held mm=" << held.x << '/' << held.y << " released mm=" << released.x << '/' << released.y << '\n';
            if (distance>0.f) { Check(contacts>0,"Missing sustained pair pressure"); }
            return std::make_pair(held,released);
        };
        const auto unloaded = squeeze(0.f), loaded = squeeze(.005f);
        const auto reaction = loaded.first - unloaded.first;
        Check(reaction.x>.01f && reaction.y>.01f,"Tissue pressure did not move both surfaces apart");
        Check(glm::length(loaded.second-unloaded.second)<.25f,"Paired tissue did not relax after release");

        for (int side : {-1,1})
        {
            const auto palm = static_cast<std::uint32_t>(f.Index(side<0 ? "hand_l" : "hand_r"));
            rig.touches = {{{palm,palm,{-.061f,0,0},{.061f,0,0},.018f,0},.4f,0.f}};
            const auto bone = f.Index(side<0 ? "chest_2_l" : "chest_2_r");
            glm::vec3 target(globals[bone][3]);
            target.z = -1.f;
            for (std::size_t j=0; j<skin.influences.size(); ++j)
            {
                const auto& w = skin.influences[j];
                const auto p = skin.referenceVertices[j].position;
                for (int k=0; k<4; ++k)
                {
                    if (w.joints[k]==bone && w.weights[k]>.4f && p.z>target.z) { target=p; }
                }
            }
            Check(target.z>0,"Missing weighted centre of surface");
            // The split deviatoric/volume XPBD solve has a small residual
            // even at rest. Measure response against the unloaded trajectory
            // of the same material with exactly the same time stepping.
            std::array<glm::vec3,157> reference{}, covering{};
            const auto slide = [&](float mu, float direction)
            {
                rig.touches.front().friction=mu;
                glm::vec3 peak(0), residual(0);
                for (int frame=0; frame<=156; ++frame)
                {
                    const float press = glm::clamp((std::min)(float(frame),60.f-frame)/12.f,0.f,1.f);
                    const float travel = direction*(glm::clamp((frame-16.f)/30.f,0.f,1.f)-.5f)*.024f;
                    globals[palm] = glm::translate(glm::mat4(1.f),target+glm::vec3(travel,0,.047f-.034f*press*std::abs(direction)));
                    dbg.points.clear();
                    dbg.tissueTets=dbg.tissueContacts=0;
                    dbg.tissueVolumeError=0;
                    tissue.Step(globals,glm::mat4(1.f),frame ? 1.f/120.f : 0.f,rig,&dbg);
                    if (!frame) { continue; }
                    Check(dbg.points.size()==2,"Contact inverted a tissue element");
                    const auto& info = dbg.points[dbg.points[0].side==side ? 0 : 1];
                    Check(info.side==side && info.touch.y<=mu*info.touch.x+1.e-6f,"Friction exceeded normal load");
                    if (frame>65) { Check(info.touch.x==0,"Contact after release"); }
                    if (frame%4 && frame!=1) { continue; }
                    pose->vertices=skin.referenceVertices;
                    dirty.clear();
                    tissue.Apply(*pose,1.f,dirty,component,UINT32_MAX);
                    auto delta=measure("Skin",target,.024f);
                    auto dress=measure("Dress",target,.035f);
                    if (!direction) { reference[frame]=delta; covering[frame]=dress; }
                    delta-=reference[frame];
                    dress-=covering[frame];
                    if (frame==1) { Check(glm::length(delta)<.001f,"Seek retained contact momentum"); }
                    if (frame==40) { peak={-delta.z,delta.x,-dress.z}; }
                    residual=delta;
                    csv << int(solver) << ',' << side << ',' << mu << ',' << direction << ',' << frame
                        << ',' << -delta.z << ',' << delta.x << ',' << -dress.z << ',' << 1000.f*info.touch.x
                        << ',' << 1000.f*info.touch.y << ',' << dbg.tissueVolumeError << '\n';
                }
                Check(glm::length(residual)<.25f,"Contact did not relax");
                return peak;
            };
            slide(0,0);
            const auto none=slide(0,1), forward=slide(.45f,1), reverse=slide(.45f,-1);
            report << "touch solver=" << int(solver) << " side=" << side << " pressure=" << forward.x
                   << "mm dress=" << forward.z << "mm shear=" << forward.y-none.y << "/" << reverse.y-none.y << "mm\n";
            Check(forward.x>.05f && forward.z>.01f,"No pressure through fitted garment");
            Check(forward.y>none.y+.015f && reverse.y<none.y-.015f,"Missing directional surface friction");
        }
    }
    Check(bool(csv),"Could not record tissue contact series");
}
