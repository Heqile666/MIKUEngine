#pragma once
#include <glm/glm.hpp>
#include <cstdint>

namespace MIKU
{
    // Local-space motion shared by authored emitters and render proxies. No scene objects or device handles.
    struct ParticleMotion
    {
        static constexpr const char* StateInput = "ParticleState";
        std::uint32_t particlesPerSource = 1, seed = 1;
        float lifetime = 2.f;
        glm::vec3 spawnExtent{0.f};
        glm::vec3 velocity{0.f, .1f, 0.f}, velocitySpread{0.f}, acceleration{0.f};
        float startScale = 1.f, endScale = 1.f, spinDegreesPerSecond = 0.f;
        float fadeIn = .1f, fadeOut = .25f;
    };

    struct ParticleEmitterProxy
    {
        ParticleMotion motion;
        double cycles = 0.0;
    };
}
