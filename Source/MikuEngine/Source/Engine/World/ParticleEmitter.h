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

    // Each authored mesh instance is a source. A steady stream is already distributed over its lifetime at t=0.
    struct ParticleEmitter : ParticleMotion
    {
        static constexpr std::size_t MaxParticles = 16384;
        bool faceCamera = true;
        // Keep authored source order inside one translucent emitter instead of sorting each particle by depth.
        bool preserveParticleOrder = false;
        float playbackRate = 1.f, startTime = 0.f;

        bool operator==(const ParticleEmitter& other) const;
        bool IsValid(std::size_t sourceCount) const;
        double Cycles(double worldSeconds) const { return (startTime + worldSeconds * playbackRate) / lifetime; }
        ParticleSample Sample(double worldSeconds, std::uint32_t index) const;
    };
}
