#include "mikupch.h"
#include "SecondaryMotionSolver.h"
#include "MeshSkinning.h"
#include "SkeletalMeshPose.h"
#include "TrainCloth.h"
#include <glm/gtc/constants.hpp>
#include <algorithm>
#include <cmath>

namespace MIKU
{
    namespace
    {
        using Vec = glm::vec3;
        using Mat = glm::mat3;

        Vec Position(const glm::mat4& m) { return Vec(m[3]); }
        Vec Transform(const glm::mat4& m, Vec p) { return Vec(m * glm::vec4(p, 1.f)); }
        bool Valid(Vec v) { return std::isfinite(glm::dot(v, v)); }
        float MaxScale(const Mat& m)
        {
            return std::sqrt((std::max)({glm::dot(m[0], m[0]), glm::dot(m[1], m[1]), glm::dot(m[2], m[2])}));
        }

        Vec Unit(Vec v, Vec fallback)
        {
            const float length2 = glm::dot(v, v);
            return length2 > 1e-14f && std::isfinite(length2) ? v / std::sqrt(length2) : fallback;
        }

        Vec Perpendicular(Vec axis, Vec hint)
        {
            const Vec tangent = hint - axis * glm::dot(axis, hint);
            if (glm::dot(tangent, tangent) > 1e-12f) { return glm::normalize(tangent); }
            return glm::normalize(glm::cross(axis, std::abs(axis.y) < .9f ? Vec(0, 1, 0) : Vec(1, 0, 0)));
        }

        // Exact response to constant forcing over this substep, including critical and overdamping.
        void Integrate(Vec& x, Vec& v, const Vec& force, float frequency, float damping, float dt)
        {
            const float w = glm::two_pi<float>() * frequency;
            const float k = damping * w;
            const float d2 = w * w - k * k;
            float c, s;
            if (std::abs(d2) * dt * dt < 1e-6f)
            {
                c = std::exp(-k * dt);
                s = dt * c;
            }
            else if (d2 > 0)
            {
                const float d = std::sqrt(d2), decay = std::exp(-k * dt);
                c = decay * std::cos(d * dt);
                s = decay * std::sin(d * dt) / d;
            }
            else
            {
                const float d = std::sqrt(-d2);
                const float slow = std::exp((-k + d) * dt), fast = std::exp((-k - d) * dt);
                c = (slow + fast) * .5f;
                s = (slow - fast) * (.5f / d);
            }
            const Vec equilibrium = force / (w * w);
            const Vec relative = x - equilibrium;
            x = equilibrium + relative * (c + k * s) + v * s;
            v = v * (c - k * s) - relative * (w * w * s);
        }

        bool LimitSpring(Vec& x, Vec& v, Vec radii)
        {
            // Zero-radius axes lock independently.
            for (int i = 0; i < 3; ++i)
            {
                if (radii[i] <= 0.f) { x[i] = v[i] = 0.f; radii[i] = 1.f; }
            }
            const float length = glm::length(x / radii);
            if (length <= 1.f) { return false; }
            x /= length;
            const Vec n = glm::normalize(x / (radii * radii));
            v -= n * (std::max)(0.f, glm::dot(v, n));
            return true;
        }

        // Compress the displayed excursion smoothly near the ellipsoid. Retain a
        // bounded amount of energy in the integrator so contact can rebound.
        Vec SpringDisplacement(Vec& x, Vec& v, Vec radii, bool& hit)
        {
            LimitSpring(x, v, radii * 1.4f);
            const float length = glm::length(x / glm::max(radii, Vec(1e-7f)));
            if (length <= .72f) { return x; }
            hit |= length >= 1.f;
            return x * ((.72f + .28f * std::tanh((length - .72f) / .28f)) / length);
        }

        Vec Cone(Vec axis, Vec direction, float cosine)
        {
            if (glm::dot(axis, direction) >= cosine) { return direction; }
            return axis * cosine + Perpendicular(axis, direction) * std::sqrt((std::max)(0.f, 1.f - cosine * cosine));
        }

        // Bone rotations compose before local scale. Express a shortest-arc
        // swing in that frame, including on mirrored or non-uniform rigs.
        Mat SwingFrame(const Mat& bind, const Mat& posed)
        {
            const Mat local = glm::inverse(bind) * posed;
            Mat result = posed;
            for (int k = 0; k < 3; ++k) { result[k] /= glm::length(local[k]); }
            return result;
        }

        glm::quat TissueSwing(const Mat& inverseFrame, Vec span, Vec displacement, float limit)
        {
            const Vec from = inverseFrame * span;
            if (glm::dot(from, from) < 1.e-8f) { return glm::quat(1.f, 0.f, 0.f, 0.f); }
            const Vec axis = glm::normalize(from);
            const Vec to = Unit(from + inverseFrame * displacement, axis);
            return glm::normalize(glm::quat(axis, Cone(axis, to, std::cos(limit))));
        }

        // Intersect the bone's reach sphere with the exclusion sphere at the closest capsule point.
        // A straight push along the collision normal would collapse back into the collider for axial hits.
        bool Contact(Vec root, Vec& tip, float radius, SecondaryMotionDebug::Segment& capsule)
        {
            const Vec span = capsule.b - capsule.a;
            const float span2 = glm::dot(span, span);
            const float t = span2 > 1e-12f ? std::clamp(glm::dot(tip - capsule.a, span) / span2, 0.f, 1.f) : 0.f;
            const Vec center = capsule.a + span * t;
            const float clearance = capsule.radius + radius;
            if (glm::dot(tip - center, tip - center) >= clearance * clearance) { return false; }
            capsule.hit = true;
            const float d = glm::length(root - center), l = glm::length(tip - root);
            if (d > 1e-7f && l > 1e-7f)
            {
                const float cosine = std::clamp((clearance * clearance - d * d - l * l) / (2.f * d * l), -1.f, 1.f);
                tip = root + l * Cone((root - center) / d, (tip - root) / l, cosine);
            }
            return true;
        }

        // A long guide can cross an arm even with both endpoints outside.
        // Project the closest interior point and rotate the entire span with it.
        bool SpanContact(Vec root, Vec& tip, float radius, SecondaryMotionDebug::Segment& capsule)
        {
            const Vec u = tip - root, v = capsule.b - capsule.a, w = root - capsule.a;
            const float uu = glm::dot(u,u), vv = glm::dot(v,v), uv = glm::dot(u,v);
            if (!(uu > 1.e-12f)) { return false; }
            const float uw = glm::dot(u,w), vw = glm::dot(v,w);
            const float det = uu * vv - uv * uv;
            float t = det > 1.e-6f * uu * vv ? std::clamp((uv * vw - vv * uw) / det, 0.f, 1.f) : .5f;
            const float q = vv > 1.e-12f ? std::clamp((vw + t * uv) / vv, 0.f, 1.f) : 0.f;
            t = std::clamp((q * uv - uw) / uu, 0.f, 1.f);
            // The root is immovable in this pass. Its parent handles contact
            // there. The endpoint is always tested separately.
            if (t <= .05f || t >= .9999f) { return false; }
            Vec mid = root + u * t;
            if (!Contact(root, mid, radius, capsule)) { return false; }
            tip = root + (mid - root) / t;
            return true;
        }
    }

    void SecondaryMotionSolver::Step(const MotionRig& rig, const MeshSkinning& skin, const std::vector<glm::mat4>& globals,
                                     const glm::mat4& entityToWorld, float dt, std::vector<BonePose>& offsets,
                                     SecondaryMotionDebug* debug, unsigned chainLimit, MotionSolver method,
                                     const TrainCloth* feedback)
    {
        if (debug)
        {
            debug->segments.clear();
            debug->points.clear();
            debug->tissueTets = debug->tissueContacts = debug->tissuePairContacts = 0;
            debug->tissueVolumeError = 0.f;
        }
        garmentColliders = rig.colliders;
        const auto& bones = skin.skeleton.bones;
        const Mat world(entityToWorld);
        if (globals.size() != bones.size() || offsets.size() != bones.size() || !(dt >= 0.f) ||
            !std::isfinite(dt) || !(std::abs(glm::determinant(world)) > 1e-12f))
        { particles.clear(); springs.clear(); volumes.clear(); return; }
        const float worldScale = MaxScale(world);
        const Mat inverseWorld = glm::inverse(world);
        const auto parentBind = [&](std::uint32_t joint)
        {
            const auto& bone = bones[joint];
            const Mat bind(bone.localBind);
            return bone.parent < 0 ? bind : Mat(globals[bone.parent]) * bind;
        };

        springs.resize(rig.springs.size());
        if (method == MotionSolver::Legacy) { volumes.clear(); }
        else if (volumes.size() != rig.springs.size())
        {
            volumes.resize(rig.springs.size());
            for (std::size_t i = 0; i < volumes.size(); ++i) { volumes[i].Bind(skin, rig.springs[i]); }
        }
        for (std::size_t i = 0; i < rig.springs.size(); ++i)
        {
            const auto& spring = rig.springs[i];
            const auto& tuning = spring.tuning;
            Spring& state = springs[i];
            const auto invalidate = [&] {
                state = {};
                if (i < volumes.size()) { volumes[i].Reset(); }
            };
            const Vec anchor = Transform(entityToWorld, Position(globals[spring.sample]));
            const Mat parent = parentBind(spring.write);
            const Vec along = Position(globals[spring.axisEnd]) - Position(globals[spring.axisStart]);
            if (!Valid(anchor) || !(std::abs(glm::determinant(parent)) > 1e-12f) || !(glm::dot(along, along) > 1e-12f))
            { invalidate(); continue; }

            // Orthogonal anatomical axes avoid depending on the imported bone roll or the mirrored side.
            if (dt == 0.f) { state = {}; }
            const Vec axis = glm::normalize(along);
            const Vec across = Position(globals[spring.sideEnd]) - Position(globals[spring.sideStart]);
            const Vec projected = across - axis * glm::dot(axis, across);
            state.lateral = Perpendicular(axis, glm::dot(projected, projected) > 1e-10f ? projected : state.lateral);
            const Mat frame(axis, state.lateral, glm::cross(axis, state.lateral));
            // Some rear thigh helpers are parented to the pelvis. Sample the upper
            // leg as well, so a planted pelvis doesn't suppress a swinging leg.
            const Vec driver = spring.thigh ? anchor - world * (along * .20f) : anchor;
            const Vec travel = driver - state.anchor;
            bool hit = false;
            Vec input(0.f);
            if (state.samples == 2)
            {
                const Vec acceleration = (travel - state.travel) / (dt * dt);
                state.acceleration += (acceleration - state.acceleration) * (1.f - std::exp(-dt / .015f));
                const float cap = spring.thigh ? 30.f : 20.f;
                input = glm::transpose(frame) * (inverseWorld * state.acceleration);
                input /= std::sqrt(1.f + glm::dot(input, input) / (cap * cap));
                if (spring.thigh) { input.x *= .22f; }
            }
            else { ++state.samples; }
            if (method != MotionSolver::Legacy)
            {
                auto& volume = volumes[i];
                const Vec pressure = spring.thigh && feedback ? feedback->ContactReaction(spring.axisEnd) : Vec(0.f);
                volume.Step(method, spring, frame, globals, rig.colliders, frame * input, pressure, dt, debug);
                state.offset = glm::transpose(frame) * volume.outer;
                state.innerOffset = glm::transpose(frame) * volume.inner;
            }
            else if (dt > 0.f)
            {
                // Two responses to the same inertial force. The attachment is
                // stiffer and settles earlier than the outer tissue.
                const Vec force = -tuning.gain * input;
                Integrate(state.offset, state.velocity, force, tuning.frequency, tuning.damping, dt);
                Integrate(state.innerOffset, state.innerVelocity, force, tuning.frequency * 1.65f,
                          (std::max)(.45f, tuning.damping), dt);
            }
            state.anchor = driver;
            state.travel = travel;
            const Vec delta = frame * (SpringDisplacement(state.offset, state.velocity, tuning.limits, hit) * tuning.weight);
            const Vec inner = frame * (SpringDisplacement(state.innerOffset, state.innerVelocity, tuning.limits, hit) * tuning.weight);
            if (!Valid(delta) || !Valid(inner)) { invalidate(); continue; }
            if (method != MotionSolver::Legacy)
            {
                volumes[i].SetDisplayLimit(tuning.weight, delta);
                if (spring.thigh)
                {
                    // Move the garment contact surface with the deforming pad.
                    // Pressure measured by the cloth feeds the next fixed step.
                    for (auto& shape : garmentColliders)
                    {
                        if (shape.a != spring.axisEnd || shape.b != spring.axisStart) { continue; }
                        const Mat hip(globals[shape.a]), knee(globals[shape.b]);
                        if (std::abs(glm::determinant(hip)) < 1.e-10f || std::abs(glm::determinant(knee)) < 1.e-10f) { continue; }
                        shape.offsetA += glm::inverse(hip) * delta;
                        shape.offsetB += glm::inverse(knee) * (.2f * delta);
                    }
                }
            }
            Vec base = delta;
            if (spring.write != spring.sample)
            {
                // A translated chain slides as a block. Swing the attachment toward
                // the outer mass, then express only the remaining displacement in
                // the rotated child frame. The measured endpoint stays unchanged.
                const Mat child = parentBind(spring.sample);
                const Mat pivotPose(globals[spring.write]), tipPose(globals[spring.sample]);
                if (!(std::abs(glm::determinant(child)) > 1e-12f) ||
                    !(std::abs(glm::determinant(pivotPose)) > 1e-12f) ||
                    !(std::abs(glm::determinant(tipPose)) > 1e-12f)) { invalidate(); continue; }
                const Vec span = Position(globals[spring.sample]) - Position(globals[spring.write]);
                const Mat pivot = SwingFrame(parent, pivotPose), toPivot = glm::inverse(pivot);
                base = .28f * delta + .25f * inner;
                const glm::quat swing = TissueSwing(toPivot, span, delta - base, glm::radians(10.f));
                const Mat turn = pivot * glm::mat3_cast(swing) * toPivot;
                const Vec residual = delta - base - (turn * span - span);
                offsets[spring.write].rotation = swing;
                offsets[spring.sample].translation = glm::inverse(turn * child) * residual;
                // Differential acceleration also bends the outer layer. Rotation
                // here affects the surrounding skin without moving the joint twice.
                const Mat tip = turn * SwingFrame(child, tipPose);
                offsets[spring.sample].rotation = TissueSwing(glm::inverse(tip), turn * span,
                    .55f * (delta - inner), glm::radians(8.f));
            }
            else if (spring.thigh)
            {
                // A single helper can express a small displacement gradient as
                // a rotation. Preserve volume and leave the leg's IK chain intact.
                const Mat posed(globals[spring.write]);
                if (!(std::abs(glm::determinant(posed)) > 1e-12f)) { state = {}; continue; }
                const Vec bend = glm::cross(axis, inner - delta);
                const float angle = (std::min)(.09f, glm::length(bend) / .14f);
                if (angle > 1e-6f)
                {
                    offsets[spring.write].rotation = glm::angleAxis(angle, Unit(glm::inverse(posed) * bend, Vec(1, 0, 0)));
                }
            }
            offsets[spring.write].translation = glm::inverse(parent) * base;
            if (debug)
            {
                const Vec r = tuning.limits;
                const auto sideJoint = spring.thigh ? spring.axisEnd : spring.write;
                const int side = sideJoint == spring.sideStart ? -1 : sideJoint == spring.sideEnd ? 1 : 0;
                debug->points.push_back({anchor, anchor + world * delta, worldScale * (std::max)({r.x, r.y, r.z}),
                                         hit, spring.thigh, side});
            }
        }

        capsules.clear();
        for (const auto& collider : garmentColliders)
        {
            const auto a = entityToWorld * globals[collider.a];
            const auto b = entityToWorld * globals[collider.b];
            const float scale = (std::max)(MaxScale(Mat(a)), MaxScale(Mat(b)));
            capsules.push_back({Transform(a, collider.offsetA), Transform(b, collider.offsetB), collider.radius * scale, false});
        }

        std::size_t count = 0;
        const auto chains = (std::min)(rig.chains.size(), static_cast<size_t>(chainLimit));
        for (size_t i = 0; i < chains; ++i)
        { if (!rig.chains[i].joints.empty()) { count += rig.chains[i].joints.size() - 1; } }
        particles.resize(count);
        std::size_t cursor = 0;
        for (size_t i = 0; i < chains; ++i)
        {
            const auto& chain = rig.chains[i];
            const auto& tuning = chain.tuning;
            const float cone = std::cos(tuning.limits.x);
            const bool dynamic = method != MotionSolver::Legacy || !chain.segments.empty();
            const HairSegment defaults;
            Particle* previous = nullptr;
            Vec parentAxis(0.f);
            float arcLength = 0.f;
            // Transform from the animated world frame into the solved frame of the preceding joint.
            Mat rotation(1.f);
            Vec translation(0.f);
            for (std::size_t j = 1; j < chain.joints.size(); ++j)
            {
                const auto joint = chain.joints[j - 1], child = chain.joints[j];
                Particle& point = particles[cursor++];
                const auto& params = j <= chain.segments.size() ? chain.segments[j - 1] : defaults;
                const float radius = (params.radius < 0.f ? tuning.limits.y : params.radius) * worldScale;
                const Vec original = Transform(entityToWorld, Position(globals[joint]));
                const Vec target = Transform(entityToWorld, Position(globals[child]));
                const Vec root = rotation * original + translation;
                const Vec travel = target - point.anchor;
                if (dt == 0.f || !point.seeded)
                {
                    point = {};
                    point.seeded = true;
                    point.anchor = target;
                    previous = nullptr;
                    if (debug) { debug->segments.push_back({root, target, 0.f, false}); }
                    continue;
                }

                // Longer strands respond more slowly towards the tip. Limit the *input* acceleration
                // so a sharply keyed root cannot launch every particle into its cone stop.
                arcLength += glm::distance(Position(globals[joint]), Position(globals[child]));
                const float h = glm::two_pi<float>() * tuning.frequency * dt / std::sqrt(1.f + 2.5f * arcLength);
                const float damping = tuning.damping * h;
                const float cap = (dynamic ? 24.f : 12.f) * worldScale * dt * dt;
                Vec impulse = travel - point.travel;
                impulse *= cap / std::sqrt(cap * cap + glm::dot(impulse, impulse));
                // Damped Verlet in coordinates relative to the animation. Constant speed causes no drag.
                const Vec gravity(0.f, -.25f * worldScale * tuning.gain, 0.f);
                const Vec predicted = target + (2.f * point.offset - (1.f - damping) * point.previousOffset
                    - tuning.gain * params.inertia * impulse + gravity * (dt * dt)) / (1.f + damping + h * h);

                // The runtime applies the quaternion before joint scale. Remove this scale to project
                // in the correct local metric, also when an ancestor has non-uniform scale.
                const Mat bind = parentBind(joint), global(globals[joint]);
                if (!(std::abs(glm::determinant(bind)) > 1e-12f) || !(std::abs(glm::determinant(global)) > 1e-12f))
                { point = {}; previous = nullptr; continue; }
                const Mat scaled = glm::inverse(bind) * global;
                Mat frame = rotation * world * global;
                for (int k = 0; k < 3; ++k) { frame[k] /= glm::length(scaled[k]); }
                const Mat inverse = glm::inverse(frame);
                const Vec from = inverse * (rotation * (target - original));
                const float length = glm::length(from);
                if (!(length > 1e-7f) || !Valid(predicted) || !Valid(from)) { point = {}; previous = nullptr; continue; }

                const Vec rest = from / length;
                const auto project = [&](Vec p)
                {
                    return Cone(rest, Unit(inverse * (p - root), rest), cone);
                };
                // Local shape matching uses the animated chord transported by
                // the already-solved parent. A compliant bend spring preserves
                // styled curls without pinning the whole guide to world space.
                Vec guided = predicted;
                if (dynamic)
                {
                    const float q = glm::two_pi<float>() * (2.f + 10.f * params.bending * params.bending) * dt;
                    const float k = q * q;
                    // Implicit drag relative to the animated guide. Scale it
                    // with the bend frequency so high stiffness cannot amplify
                    // a pulse as it travels down successive child segments.
                    const float drag = tuning.damping * q;
                    const Vec localRest = root + rotation * (target - original);
                    guided = target + (predicted - target + k * (localRest - target) + drag * point.offset) /
                                      (1.f + k + drag);
                    // Mobility acts as an attachment on the guide. Fractional
                    // display weights are applied once, at render resolution.
                    const float fixed = 1.f - params.mobility;
                    const float lock = fixed * fixed;
                    guided = glm::mix(guided, target, lock * dt / (lock * dt + .08f * params.mobility));
                }
                Vec direction = project(guided);
                Vec tip = root + frame * (direction * length);
                const Vec projection = tip - guided;
                bool hit = false;
                for (int iteration = 0; iteration < 3; ++iteration)
                {
                    bool moved = false;
                    for (std::size_t k = 0; k < capsules.size(); ++k)
                    {
                        if (!(chain.mask & rig.colliders[k].mask)) { continue; }
                        if (dynamic) { moved |= SpanContact(root, tip, radius, capsules[k]); }
                        moved |= Contact(root, tip, radius, capsules[k]);
                    }
                    if (!moved) { break; }
                    hit = true;
                    direction = project(tip);
                    tip = root + frame * (direction * length);
                }

                // A projection is a position correction, not an extra impulse. Bound the implied
                // Verlet velocity as well so a hard contact cannot energize all its descendants.
                const Vec solved = tip - target;
                const Vec velocityStep = solved - point.offset;
                const float maxStep = (.24f + .8f * arcLength) * worldScale * dt;
                const float transfer = hit ? 0.f : maxStep / (std::max)(maxStep, glm::length(velocityStep));
                point.previousOffset = solved - transfer * velocityStep;
                point.offset = solved;
                point.travel = travel;
                point.anchor = target;

                // Dynamic Follow-the-Leader velocity correction, adapted to
                // articulated guides. Feed the child's projection back into
                // the tangent velocity of its parent. Never add collision
                // impulses or normal velocity to a length-constrained link.
                if (dynamic && previous && !hit)
                {
                    const Vec tangent = projection - parentAxis * glm::dot(projection, parentAxis);
                    const float feedbackLimit = .35f * maxStep;
                    const float scale = feedbackLimit / (std::max)(feedbackLimit, glm::length(tangent));
                    previous->previousOffset += (.42f * scale * params.mobility) * tangent;
                }
                previous = hit || params.mobility <= 0.f ? nullptr : &point;
                parentAxis = Unit(tip - root, Vec(0.f));

                // Post-multiply the shortest swing to retain the authored twist and pass the actual
                // blended parent transform on to the next segment.
                const glm::quat swing(rest, direction);
                const auto applied = glm::normalize(glm::slerp(glm::quat(1.f, 0.f, 0.f, 0.f), swing, tuning.weight));
                offsets[joint].rotation = applied;
                rotation = frame * glm::mat3_cast(applied) * inverse * rotation;
                translation = root - rotation * original;
                if (debug) { debug->segments.push_back({root, rotation * target + translation, 0.f, hit}); }
            }
        }
        if (debug) { debug->segments.insert(debug->segments.end(), capsules.begin(), capsules.end()); }
    }

    void SecondaryMotionSolver::ApplyTissue(SkeletalMeshPose& pose, const std::vector<glm::mat4>& clean,
                                             float fade, std::vector<std::uint32_t>& changed) const
    {
        std::vector<std::uint32_t> dirty;
        for (const auto& volume : volumes) { volume.Apply(pose, clean, dirty, fade); }
        pose.CommitVertexOverrides(changed, dirty);
    }
}
