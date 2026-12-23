// Include after HairContactCases.h. Count actual transverse intersections, not
// guide/capsule contacts. Neither open hair nor the dress has a reliable inside.
namespace HairDrape
{
    using namespace RunContact;
    enum Part : unsigned { All, Skirt, Train, Upper, Trim, Parts };

    // Compare consecutive velocities on the same hair tip in the head frame.
    // The ratio is 0 for steady motion and 2 for equal, opposite steps.
    // Count >90 degree turns only while moving, ignoring subpixel roundoff.
    struct Turns
    {
        double pairEnergy = 0., deltaEnergy = 0.;
        size_t moving = 0, reversed = 0;
        void Add(V v, V last, V delta)
        {
            const double a = glm::dot(v,v), b = glm::dot(last,last);
            pairEnergy += .5 * (a + b);
            deltaEnergy += glm::dot(delta,delta);
            constexpr double minStep = .1; // mm per 60 Hz frame
            if ((std::min)(a,b) < minStep * minStep) { return; }
            ++moving;
            if (glm::dot(v,last) < 0.f) { ++reversed; }
        }
        double Ratio() const { return pairEnergy > 0. ? std::sqrt(deltaEnergy / pairEnergy) : 0.; }
    };

    struct Stats
    {
        std::array<unsigned, Parts> cuts{};
        unsigned added = 0;
        float step = 0.f, second = 0.f, peak = 0.f;
        unsigned stretched = 0;
        float excess = 0.f;
        glm::dvec3 center{0.};
        Turns turns;
    };
    struct Trace
    {
        std::vector<V> previous, velocity;
        std::array<double, Parts> sums{};
        double step2 = 0., second2 = 0.;
        unsigned peakCuts = 0, peakCutsFrame = 0, peakFrame = 0;
        float peak = 0.f;
        double stretchPercent = 0.;
        float maxExcess = 0.f;
        std::vector<float> steps;
        std::vector<Turns> turns;
        float highestTips = -1.e10f, finalTips = 0.f;
        struct Tip
        {
            glm::dvec3 mean{0.}, smooth{0.}, smoothMean{0.};
        };
        std::vector<Tip> samples;
        glm::dvec3 minCenter{0.}, maxCenter{0.};
        double swing2 = 0., smoothSwing2 = 0.;

        // Use the same distal *render vertices* in every pose. Removing the
        // rigid head motion leaves local swing, twist and contact corrections.
        void Sample(const SkeletonPoseView& pose, size_t head, const std::vector<Index>& tips,
                    unsigned frame, Stats& stats)
        {
            if (previous.empty())
            {
                previous.resize(tips.size());
                velocity.resize(tips.size());
                samples.resize(tips.size());
            }
            const double blend = 1. - std::exp(-1. / (60. * .070));
            const auto inv = glm::inverse(pose.modelTransforms->at(head));
            double speed = 0., delta = 0.;
            double height = 0.;
            for (size_t i = 0; i < tips.size(); ++i)
            {
                const V point = pose.vertices->at(tips[i]).position;
                height += point.y - pose.modelTransforms->at(head)[3].y;
                const V p = V(inv * glm::vec4(point, 1.f)) * 1000.f;
                // Track each vertex about its own time mean. Averaging before
                // measuring would cancel locks that swing in opposite directions.
                auto& sample = samples[i];
                const glm::dvec3 pos(p);
                stats.center += pos;
                const auto diff = pos - sample.mean;
                sample.mean += diff / double(frame);
                swing2 += glm::dot(diff, pos - sample.mean);
                if (frame == 1) { sample.smooth = pos; }
                else { sample.smooth += (pos - sample.smooth) * blend; }
                const auto filtered = sample.smooth - sample.smoothMean;
                sample.smoothMean += filtered / double(frame);
                smoothSwing2 += glm::dot(filtered, sample.smooth - sample.smoothMean);
                const V v = frame > 1 ? p - previous[i] : V(0.f);
                const V a = frame > 2 ? v - velocity[i] : V(0.f);
                if (frame > 2) { stats.turns.Add(v, velocity[i], a); }
                velocity[i] = v;
                previous[i] = p;
                speed += glm::dot(v, v);
                delta += glm::dot(a, a);
                stats.peak = (std::max)(stats.peak, glm::length(a));
            }
            Check(std::isfinite(speed + delta), "Non-finite hair displacement");
            stats.center /= double(tips.size());
            minCenter = frame == 1 ? stats.center : glm::min(minCenter, stats.center);
            maxCenter = frame == 1 ? stats.center : glm::max(maxCenter, stats.center);
            stats.step = float(std::sqrt(speed / tips.size()));
            stats.second = float(std::sqrt(delta / tips.size()));
            steps.push_back(stats.step);
            turns.push_back(stats.turns);
            finalTips = float(1000. * height / tips.size());
            highestTips = (std::max)(highestTips, finalTips);
            step2 += speed / tips.size();
            second2 += delta / tips.size();
            if (stats.peak > peak) { peak = stats.peak; peakFrame = frame; }
            for (unsigned r = 0; r < Parts; ++r) { sums[r] += stats.cuts[r]; }
            if (stats.cuts[All] > peakCuts) { peakCuts = stats.cuts[All]; peakCutsFrame = frame; }
        }

        void ReportTurns(size_t window) const
        {
            Turns sum;
            for (size_t i = turns.size() - window; i < turns.size(); ++i)
            {
                sum.pairEnergy += turns[i].pairEnergy;
                sum.deltaEnergy += turns[i].deltaEnergy;
                sum.moving += turns[i].moving;
                sum.reversed += turns[i].reversed;
            }
            report << ", second/step RMS ";
            if (sum.moving) { report << sum.Ratio(); }
            else { report << "n/a"; }
            report << ", reversed/moving tip pairs " << sum.reversed << '/' << sum.moving;
        }

        void ReportSwing() const
        {
            const double count = double(steps.size()) * samples.size();
            const auto span = maxCenter - minCenter;
            std::ostringstream summary;
            summary << std::fixed << std::setprecision(2)
                    << ", tip swing RMS raw/LP70ms (mm) " << std::sqrt(swing2 / count) << '/'
                    << std::sqrt(smoothSwing2 / count) << ", tip center p-p XYZ (mm) "
                    << span.x << '/' << span.y << '/' << span.z;
            report << summary.str();
            ReportTurns(turns.size());
        }

        // Compare equal windows. The last 0.2 s of JumpStudy has no further
        // head or arm rotation. Do not pause the player, which freezes physics.
        void ReportRecovery() const
        {
            const size_t window = 12;
            if (steps.size() <= window) { return; }
            double sum = 0., peakSum = 0.;
            for (size_t i = 1; i < steps.size(); ++i)
            {
                sum += double(steps[i]) * steps[i];
                if (i > window) { sum -= double(steps[i-window]) * steps[i-window]; }
                if (i >= window) { peakSum = (std::max)(peakSum, sum); }
            }
            report << ", tip step RMS peak/final 200 ms (mm/frame) " << std::sqrt(peakSum / window)
                   << '/' << std::sqrt((std::max)(0., sum) / window)
                   << ", mean tip height drop from peak (mm) " << highestTips - finalTips;
            report << ", final 200 ms";
            ReportTurns(window);
        }
    };
}

// Farthest 10% of unique Hair positions from the head in the bind pose.
std::vector<RunContact::Index> HairTipSamples(const MeshAsset& mesh, size_t head)
{
    using namespace RunContact;
    const auto& skin = *mesh.skin;
    const V pivot(skin.referenceGlobals.at(head)[3]);
    std::map<std::array<float, 3>, Index> welded;
    for (size_t k = 0; k < mesh.sections.size(); ++k)
    {
        if (mesh.info.slots.at(mesh.info.sectionSlots.at(k)).name != "Hair") { continue; }
        const auto& draw = mesh.sections[k];
        for (Index v = draw.firstVertex; v < draw.firstVertex + draw.vertexCount; ++v)
        {
            const auto p = skin.referenceVertices[v].position;
            welded.emplace(std::array<float, 3>{p.x, p.y, p.z}, v);
        }
    }
    std::vector<Index> tips;
    for (const auto& entry : welded) { tips.push_back(entry.second); }
    const auto distance2 = [&](Index v) {
        const V d = skin.referenceVertices[v].position - pivot;
        return glm::dot(d, d);
    };
    std::sort(tips.begin(), tips.end(), [&](Index i, Index j) { return distance2(i) > distance2(j); });
    tips.resize((tips.size() + 9) / 10);
    Check(!tips.empty(), "No hair tips");
    return tips;
}

// Run the actual HairStudy settings without .settings overrides. The keyed
// trajectory is a diagnostic reference only. Validate against the skeleton,
// temporal continuity and independent replays of the same body animation.
void TestHairFlow(Fixture& f, const fs::path& file)
{
    using namespace HairDrape;
    EntityRegistry map;
    std::string error;
    Check(LoadMap(f.content / "Scenes/HairStudy.map", map, &error, f.content), error);
    const SkeletalMeshComponent* body = nullptr;
    for (auto id : map.GetEntities())
    {
        const auto* part = map.TryGet<SkeletalMeshComponent>(id);
        if (part && part->asset == f.key) { body = part; break; }
    }
    const auto clip = f.LoadClip("Characters/Cinderella/Animations/Run");
    Check(body && body->animationClip == clip && body->secondaryMotion.hair.mode == MotionMode::Replace &&
          body->secondaryMotion.hairPhysics.solver == HairSolver::Hybrid, "Expected HairStudy Hybrid Replace");
    auto& world = f.world;
    const auto key = f.Add(clip, false), sim = f.Add(clip, true);
    f.Rig(sim).secondaryMotion = body->secondaryMotion;
    const auto status = world.GetHairStatus(sim);
    Check(status.ready && status.chains && status.replacedTracks && status.cache.empty(),
          "Expected live hair with stripped tracks");
    const auto& mesh = f.Mesh();
    const auto head = f.Index("head");
    const auto tips = HairTipSamples(mesh, head);
    const auto* animation=world.GetBoundAnimation(sim);
    Check(animation!=nullptr,"Missing HairStudy animation");
    const unsigned period = unsigned(std::lround(animation->Duration()*60.f));
    Check(period>2, "Missing Run cycle");
    SecondaryMotionBinding binding;
    SecondaryMotionDebug info;
    binding.Load(mesh,body->secondaryMotion,clip,animation,info);
    Check(binding.rig.chains.size()==status.chains,"Unexpected guide count");
    // Live guides rotate in their parent frame. Their pivots, including
    // single-joint roots, must stay fixed there after the 100 ms handover.
    // Transform the bind translation by the current parent to allow scale.
    const auto pivotError=[&](const SkeletonPoseView& pose) {
        const auto& globals=*pose.modelTransforms;
        float peak=0.f;
        for (const auto& chain:binding.rig.chains)
        {
            for (const auto joint:chain.joints)
            {
                const auto& bone=mesh.skin->skeleton.bones.at(joint);
                const auto p=bone.localBind[3];
                const V expected(bone.parent<0 ? p : globals.at(bone.parent)*p);
                const float d=1000.f*glm::distance(expected,V(globals.at(joint)[3]));
                Check(std::isfinite(d),"Non-finite guide attachment");
                peak=(std::max)(peak,d);
            }
        }
        return peak;
    };
    std::ofstream out(file);
    out << "cycle,frame,key_x,key_y,key_z,sim_x,sim_y,sim_z,key_step,sim_step,key_second,sim_second,"
           "rms_error_mm,guide_pivot_error_mm,blend,sim_peak_second_mm,sim_reversed,sim_moving\n";
    std::vector<std::vector<V>> baseline;
    Trace ref, live;
    double squared=0., velocityDot=0.;
    float peakPivot=0.f;
    for (unsigned i=0; i<4*period; ++i)
    {
        Tick(world,1);
        const auto a = world.GetSkeletonPose(key), b = world.GetSkeletonPose(sim);
        Check(a.vertices && b.vertices && a.modelTransforms && b.modelTransforms &&
              world.GetAnimationTime(key)==world.GetAnimationTime(sim), "Run desynchronised");
        const auto& debug=Debug(world,sim);
        const float pivot=pivotError(b);
        if (i>=6)
        {
            Check(debug.blend>=.999f && debug.simulatedChains==status.chains,"Live guides lost full control");
            peakPivot=(std::max)(peakPivot,pivot);
        }
        const auto frame=i%period+1;
        if (frame==1)
        {
            if (i)
            {
                const auto inv=glm::inverse(b.modelTransforms->at(head));
                double seam2=0.;
                for (size_t j=0;j<tips.size();++j)
                {
                    const V d=V(inv*glm::vec4(b.vertices->at(tips[j]).position,1.f))*1000.f-live.previous[j];
                    seam2+=glm::dot(d,d);
                }
                Check(std::sqrt(seam2/tips.size())<30., "Run hair jumped at loop boundary");
            }
            ref={}; live={}; squared=velocityDot=0.;
        }
        HairDrape::Stats ka, kb;
        ref.Sample(a,head,tips,frame,ka);
        live.Sample(b,head,tips,frame,kb);
        if (i<2*period) { baseline.push_back(live.previous); }
        double d2=0.;
        for (size_t j=0;j<tips.size();++j)
        {
            const V d=live.previous[j]-ref.previous[j];
            d2+=glm::dot(d,d);
            velocityDot+=glm::dot(live.velocity[j],ref.velocity[j]);
        }
        squared+=d2;
        out << i/period+1 << ',' << frame;
        for (auto p : {ka.center,kb.center}) { out << ',' << p.x << ',' << p.y << ',' << p.z; }
        out << ',' << ka.step << ',' << kb.step << ',' << ka.second << ',' << kb.second << ','
            << std::sqrt(d2/tips.size()) << ',' << pivot << ',' << debug.blend << ',' << kb.peak << ','
            << kb.turns.reversed << ',' << kb.turns.moving << '\n';
        if (frame==period)
        {
            const auto rms=std::sqrt(squared/(period*tips.size()));
            const auto swing=[&](double energy) { return std::sqrt(energy/(period*tips.size())); };
            const auto verticalSpan=[](const Trace& t) { return t.maxCenter.y-t.minCenter.y; };
            report << "Cycle " << i/period+1 << ", tracks replaced " << status.replacedTracks
                   << ", worst post-blend pivot error mm " << peakPivot
                   << ", reference error mm " << rms << ", swing difference mm "
                   << swing(live.swing2)-swing(ref.swing2) << ", vertical span difference mm "
                   << verticalSpan(live)-verticalSpan(ref) << ", velocity correlation ";
            if (ref.step2>0. && live.step2>0.) { report<<velocityDot/(tips.size()*std::sqrt(ref.step2*live.step2)); }
            else { report<<"n/a"; }
            report << '\n';
            report << "Key"; ref.ReportSwing(); report << "\nHybrid"; live.ReportSwing(); report << '\n';
            Check(peakPivot<.1f,"Guide attachment or segment length changed by 0.1 mm or more");
            // Require sustained head-relative movement even after removing
            // high-frequency motion. A rigidly welded ponytail fails here.
            Check(live.step2>0. && swing(live.smoothSwing2)>1.,"No measurable independent hair motion");
            Check(std::sqrt(live.second2/live.step2)<.30, "High frequency hair jitter");
        }
    }
    Check(bool(out),"Cannot write HairFlow trace");

    // Separate the effect of renaming from removing tracks. At 60 Hz compare
    // every frame, including startup for the unmodified renamed clip. Retain
    // all common 30 Hz samples for the 30/120 Hz body-only replays.
    const auto replay=[&](const AnimationClip& source,bool bodyOnly,int fps) {
        const std::string alternate=bodyOnly ? "Characters/Cinderella/Animations/BodyOnly.anim" :
                                              "Characters/Cinderella/Animations/Renamed.anim";
        world.NewMap();
        Check(world.RegisterAnimationClip(f.key,alternate,source,&error),error);
        const auto actor=f.Add(alternate,true);
        f.Rig(actor).secondaryMotion=body->secondaryMotion;
        const auto active=world.GetHairStatus(actor);
        Check(active.ready && active.cache.empty() && active.chains==status.chains &&
              active.replacedTracks==(bodyOnly ? 0u : status.replacedTracks),"Replay guide binding changed");
        double maxRms=0.;
        const unsigned stride=fps==60 ? 1 : 2;
        for (unsigned i=stride;i<=2*period;i+=stride)
        {
            Tick(world,fps*stride/60,fps);

            const auto pose=world.GetSkeletonPose(actor);
            Check(pose.vertices && pose.modelTransforms,"Missing replay pose");
            const auto inv=glm::inverse(pose.modelTransforms->at(head));
            double sum=0.;
            for (size_t j=0;j<tips.size();++j)
            {
                const V d=V(inv*glm::vec4(pose.vertices->at(tips[j]).position,1.f))*1000.f-baseline[i-1][j];
                sum+=glm::dot(d,d);
            }
            Check(std::isfinite(sum),"Invalid hair positions");
            maxRms=(std::max)(maxRms,std::sqrt(sum/tips.size()));
        }
        report << (bodyOnly ? "Stripped " : "Renamed ") << fps << " fps, worst tip RMS difference mm " << maxRms << '\n';
        Check(maxRms<2.,bodyOnly ? "Stripped clip diverged from live solution" : "Renaming clip changed live solution");
    };
    std::set<std::string> removed;
    for (auto j : binding.hairReplaced) { removed.insert(mesh.info.boneNames.at(j)); }
    AnimationClip stripped;
    Check(stripped.Load(f.content/clip,&error),error);
    replay(stripped,false,60);
    auto& tracks=stripped.tracks;
    const auto count=tracks.size();
    tracks.erase(std::remove_if(tracks.begin(),tracks.end(),[&](const BoneTrack& t){
        return removed.count(t.bone)!=0;
    }),tracks.end());
    Check(count-tracks.size()==status.replacedTracks,"Wrong number of tracks removed");
    for (int fps : {30,60,120}) { replay(stripped,true,fps); }
}

void TestHairDrape(Fixture& f, const fs::path& file)
{
    using namespace HairDrape;
    auto& world = f.world;
    const auto& mesh = f.Mesh();
    const auto& skin = *mesh.skin;
    const auto head = f.Index("head");
    const float waist = skin.referenceGlobals.at(f.Index("pelvis"))[3].y;
    Surface tree{skin.referenceVertices, {}, {}};
    const auto tips=HairTipSamples(mesh,head);
    std::vector<Index> hair;
    unsigned groups = 0;
    for (size_t k = 0; k < mesh.sections.size(); ++k)
    {
        const auto& label = mesh.info.slots.at(mesh.info.sectionSlots.at(k)).name;
        const auto& draw = mesh.sections[k];
        if (label == "Hair")
        {
            for (Index v = draw.firstVertex; v < draw.firstVertex + draw.vertexCount; v+=3) { hair.push_back(v); }
        }
        if (label != "Dress" && label != "DressTrain" && label != "GoldLeaves") { continue; }
        for (Index v = draw.firstVertex; v + 2 < draw.firstVertex + draw.vertexCount; v += 3)
        {
            const V p = tree.Get(v).Center();
            const Part r = label == "DressTrain" ? Train : label == "GoldLeaves" ? Trim :
                           p.y < waist ? Skirt : Upper;
            const unsigned bits = 1u | (1u << r);
            groups |= bits;
            tree.faces.push_back({v, bits, p});
        }
    }
    Check(groups == (1u << Parts) - 1u && !hair.empty(), "Missing hair or garment draw");
    tree.Build(0, tree.faces.size());
    // Draw edges, including both copies of a shared edge. Comparing indexed
    // corners to their own bind lengths also captures splits at UV seams.
    const auto lengths = [](const Triangle& t) {
        return V(glm::distance(t.a, t.b), glm::distance(t.b, t.c), glm::distance(t.c, t.a));
    };
    std::vector<V> restEdges;
    restEdges.reserve(hair.size());
    for (const auto vertex : hair) { restEdges.push_back(lengths(tree.Get(vertex))); }
    std::ofstream out(file);
    Check(bool(out), "Cannot open hair drape CSV");
    out << "clip,frame,time_s,mode,hair_faces,crossing_faces,skirt,train,upper,gold_leaves,new_crossings,"
           "tip_samples,head_local_step_rms_mm,head_local_second_rms_mm,head_local_second_peak_mm,"
           "stretched_edges_pct,max_edge_excess_mm,head_local_tip_center_x_mm,head_local_tip_center_y_mm,"
           "head_local_tip_center_z_mm,second_to_step_ratio,reversed_tip_pairs,moving_tip_pairs\n";
    using HairContact::modes;
    using HairContact::modeCount;
    // A sibling .solo file skips the controls during parameter sweeps. With
    // no animation baseline the new-crossings column is unavailable (-1).
    auto solo = file;
    solo.replace_extension(".solo");
    static_assert(HairContact::solvers[modeCount-2] == HairSolver::Hybrid);
    const size_t first = fs::exists(solo) ? modeCount-1 : 0;
    for (const std::string name : {"Run", "JumpStudy"})
    {
        const auto clip = f.LoadClip("Characters/Cinderella/Animations/" + name);
        const auto actors = HairContact::AddActors(f, clip, file, first);
        HairContact::LiveCheck live(f);
        const auto* animation = world.GetBoundAnimation(actors[first]);
        Check(animation && animation->Duration() > .1f, "Missing hair drape clip");
        const unsigned frames = unsigned(std::lround(animation->Duration() * 60.f)) - 1;
        // Warm up one running cycle to exclude the fade. Omit the duplicate
        // end pose. For a jump retain take-off, landing and recovery.
        if (name=="Run") { Tick(world,frames+1); }
        Trace traces[modeCount];
        std::vector<unsigned> baseline(hair.size());
        // Query only crossing pairs. Setting the nearest radius to zero avoids
        // traversing disjoint BVH branches on open, widely separated panels.
        for (unsigned frame = 1; frame <= frames; ++frame)
        {
            Tick(world, 1);
            const auto time = world.GetAnimationTime(actors[first]);
            for (size_t m = first; m < modeCount; ++m)
            {
                const auto pose = world.GetSkeletonPose(actors[m]);
                live.Sample(m, pose, frame);
                Check(pose.vertices && pose.modelTransforms && time == world.GetAnimationTime(actors[m]),
                      "Missing or unsynchronised hair drape pose");
                Surface draw{*pose.vertices, tree.faces, tree.nodes};
                HairContact::Refit(draw);
                HairDrape::Stats stats;
                for (size_t i = 0; i < hair.size(); ++i)
                {
                    const auto t = draw.Get(hair[i]);
                    const V edges = lengths(t), excess = edges - restEdges[i];
                    for (int j = 0; j < 3; ++j)
                    {
                        if (edges[j] > 1.5f * restEdges[i][j] && excess[j] >= .003f) { ++stats.stretched; }
                        stats.excess = (std::max)(stats.excess, 1000.f * excess[j]);
                    }
                    Box box;
                    box.Add(t.a); box.Add(t.b); box.Add(t.c);
                    Hit hit;
                    hit.nearest2 = 0.f;
                    draw.Query(0, t, box, t.Center(), hit);
                    if (!m) { baseline[i] = hit.crossed; }
                    if (!hit.crossed) { continue; }
                    if (!baseline[i]) { ++stats.added; }
                    for (unsigned r = 0; r < Parts; ++r) { stats.cuts[r] += (hit.crossed >> r) & 1u; }
                }
                traces[m].Sample(pose, head, tips, frame, stats);
                const double percent = 100. * stats.stretched / (3. * hair.size());
                traces[m].stretchPercent += percent;
                traces[m].maxExcess = (std::max)(traces[m].maxExcess, stats.excess);
                out << name << ',' << frame << ',' << time << ',' << modes[m] << ',' << hair.size();
                for (const auto count : stats.cuts) { out << ',' << count; }
                out << ',' << (first ? -1 : int(stats.added)) << ',' << tips.size() << ',' << stats.step << ','
                    << stats.second << ',' << stats.peak << ',' << percent << ',' << stats.excess << ','
                    << stats.center.x << ',' << stats.center.y << ',' << stats.center.z << ',';
                if (stats.turns.moving) { out << stats.turns.Ratio(); }
                out << ',' << stats.turns.reversed << ',' << stats.turns.moving << '\n';
            }
        }
        live.Verify(file, first);
        for (size_t m = first; m < modeCount; ++m)
        {
            world.SetAnimationPlaying(actors[m], false);
            const auto& a = traces[m];
            report << name << ' ' << modes[m] << " hair vs garment mean cuts (all/skirt/train/upper/gold)";
            for (const auto sum : a.sums) { report << ' ' << sum / frames; }
            report << ", peak " << a.peakCuts << '@' << a.peakCutsFrame
                   << ", local tip step/second RMS and peak second (mm @60 Hz) "
                   << std::sqrt(a.step2 / (frames - 1)) << '/' << std::sqrt(a.second2 / (frames - 2))
                   << '/' << a.peak << '@' << a.peakFrame
                   << ", stretched edges mean % " << a.stretchPercent / frames << ", max excess mm " << a.maxExcess;
            a.ReportSwing();
            if (name == "JumpStudy") { a.ReportRecovery(); }
            report << '\n';
        }
        out.flush();
        Check(bool(out), "Cannot write hair drape CSV");
    }
}
