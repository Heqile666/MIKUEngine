#pragma once
#include "Rendering/Renderer/Scene/ParticleEmitterProxy.h"
#include <cstddef>
#include <cstdint>

namespace MIKU
{
    struct ParticleSample
    {
        glm::vec3 offset;
        float scale, rotationDegrees;
        glm::vec4 state; // Seconds, normalized age, opacity envelope, random value stable over this life.
    };

    // The mesh on this entity supplies the geometry, materials and a source per authored instance.
    struct ParticleEmitterComponent : ParticleMotion
    {
        static constexpr std::size_t MaxParticles = 16384;
        bool faceCamera = true;
        // Keep authored source order inside one translucent emitter instead of sorting each particle by depth.
        bool preserveParticleOrder = false;
        float playbackRate = 1.f, startTime = 0.f;

        bool operator==(const ParticleEmitterComponent& other) const;
        bool IsValid(std::size_t sourceCount) const;
        double Cycles(double worldSeconds) const { return (startTime + worldSeconds * playbackRate) / lifetime; }
        ParticleSample Sample(double worldSeconds, std::uint32_t index) const;
    };
}
