#pragma once
#include "ClothCollision.h"
#include <glm/glm.hpp>
#include <cstdint>
#include <string>
#include <vector>

namespace MIKU
{
    // Reference positions in mesh metres. Indices refer to their own vertex arrays.
    struct GarmentMesh
    {
        std::vector<glm::vec3> rest;
        std::vector<glm::uvec3> triangles;
        std::vector<float> mobility; // 0 pinned, 1 free
        std::vector<std::uint32_t> panel;
        std::vector<glm::vec2> uv; // Optional, warp runs along V
        std::vector<glm::vec3> bodyRest;
        std::vector<glm::uvec3> bodyTriangles;
        // Optional bind-pose contact patch for the realtime solver. Its
        // tangent plane is local and imposes no tracking force outside it.
        struct Backstop { std::uint32_t face{}; glm::vec3 bary{}; float extent{}; };
        std::vector<Backstop> backstops;
        // Per-point multiplier on the frequency of the attachment to skin.
        // Both the restoring force and relative damping use this frequency.
        std::vector<float> follow; // optional, empty = 1
        // In mesh metres. Empty or -1 inherits the frame material. A zero
        // travel distance pins the point even if its painted mobility is nonzero.
        std::vector<float> maxDistance, thickness;

        bool ValidPaint() const
        {
            if ((!maxDistance.empty() && maxDistance.size() != rest.size()) ||
                (!thickness.empty() && thickness.size() != rest.size())) { return false; }
            // Leave headroom for quantisation in the signed 16-bit bake cache.
            for (float d : maxDistance) { if (d != -1.f && !(d >= 0.f && d <= .48f)) { return false; } }
            for (float t : thickness) { if (t != -1.f && !(t >= .0001f && t <= .05f)) { return false; } }
            return true;
        }
    };

    struct GarmentMaterial
    {
        float density = .18f; // kg/m^2
        float warp = 950.f, weft = 620.f, shear = 105.f; // N/m
        float bending = .000045f; // N m
        float buckling = .42f; // remaining stiffness when buckled
        float damping = 2.4f; // 1/s
        float thickness = .003f, friction = .36f;
        float frequency = 1.25f; // Hz, weak return to animated shape
        float gain = 1.f; // inertial response to motion of the skin
        float limit = .22f; // maximum travel relative to target, metres
        float floor = 0.f;
        float motionAir = 1.f; // scale of air speed inferred from planted contact motion
        float foldSupport = .8f; // minimum preferred fraction of the relaxed pin-to-point chord
    };

    struct GarmentFrame
    {
        std::vector<glm::vec3> targets, body; // skinned in mesh metres
        GarmentMaterial material;
        glm::mat4 previousToCurrent{1.f}; // prev model -> current model, apply to particles
        glm::vec3 gravity{0.f, -9.81f, 0.f};
        float dt = 0.f; // seconds. Zero resets all history and seeds from the current pose.
        ClothCollisionSettings collision;
        glm::vec3 airVelocity{0.f}; // additional relative flow, mesh metres per second
        // Realtime kinematic capsules, in stable rig order and model metres.
        // A zero-time seed or a changed count starts a new history.
        struct Touch { glm::vec3 a, b; float radius, friction; };
        std::vector<Touch> touches;
    };

    struct GarmentStats
    {
        unsigned bodyContacts = 0, selfContacts = 0;
        unsigned iterations = 0;
        float residual = 0.f;
    };
}
