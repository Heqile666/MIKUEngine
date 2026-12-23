#pragma once
#include "Engine/World/World.h"
#include <algorithm>
#include <cmath>
#include <ostream>
#include <stdexcept>

namespace MIKU
{
    template<class Fixture>
    void TestFeisiSkirt(Fixture& f, std::ostream& report)
    {
        const auto require = [](bool ok, const char* reason)
        {
            if (!ok) { throw std::runtime_error(reason); }
        };
        World& world = f.world;
        world.NewMap();
        const auto walk = f.LoadClip("Characters/Feisi/Animations/Walk");
        const auto actor = f.Add(walk, true), control = f.Add(walk, false);
        auto& settings = f.Rig(actor).secondaryMotion;
        settings.debug = true;
        settings.hair.enabled = settings.chest.enabled = settings.thigh.enabled = false;
        const auto follow = f.Index("skirt_main");
        const auto top = f.Index("dyn_skirt_front_01_l");
        const auto tip = f.Index("dyn_skirt_front_05_l_end");
        const auto thigh = f.Index("thigh_l");
        const auto exercise = [&](MotionMode mode, bool active)
        {
            settings.skirt.mode = mode;
            float peak = 0.f;
            for (int frame = 0; frame < 24; ++frame)
            {
                world.Tick(1.f / 60.f);
                const auto* debug = world.GetSecondaryMotionDebug(actor);
                require(debug && debug->skirtColumns == (active ? 6u : 0u) && !debug->activeChains && !debug->activeSprings,
                        "Feisi skirt activation must be independent of hair and body springs");
                const auto pose = world.GetSkeletonPose(actor), clean = world.GetSkeletonPose(control);
                require(pose.modelTransforms && clean.modelTransforms, "Feisi skirt poses missing");
                const auto& a = *pose.modelTransforms;
                const auto& b = *clean.modelTransforms;
                if (!active) { require(a == b, "Feisi skirt overwrote authored animation"); continue; }
                require(a[follow] == b[follow] && a[thigh] == b[thigh] &&
                        glm::distance(a[top][3], b[top][3]) < 1.e-6f, "Feisi skirt moved its anchors or legs");
                const float delta = glm::distance(a[tip][3], b[tip][3]);
                require(std::isfinite(delta) && delta < .25f, "Unstable Feisi skirt tip");
                peak = (std::max)(peak, delta);
            }
            if (active) { require(peak > .0001f, "No Feisi hem motion"); }
            return peak;
        };
        exercise(MotionMode::Auto, false); // Walk has authored skirt animation.
        const float layered = exercise(MotionMode::Blend, true);
        exercise(MotionMode::Animation, false);
        const auto observe = f.LoadClip("Characters/Feisi/Animations/Library/Explore/Strafe/AN_Faessy_N_M_ObserveSIP");
        f.Rig(actor).animationClip = f.Rig(control).animationClip = observe;
        const float unkeyed = exercise(MotionMode::Auto, true);
        report << "Feisi six-column skirt tip peak (mm), Walk Blend=" << layered * 1000.f
               << " ObserveSIP Auto=" << unkeyed * 1000.f << '\n';
    }
}
