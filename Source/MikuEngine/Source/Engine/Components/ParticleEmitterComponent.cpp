#include "mikupch.h"
#include "ParticleEmitterComponent.h"
#include <cmath>

namespace MIKU
{
    namespace
    {
        // Counter-based sampling keeps every particle independent of update order and frame rate.
        std::uint32_t Hash(std::uint32_t value)
        {
            value ^= value >> 16;
            value *= 0x7feb352du;
            value ^= value >> 15;
            value *= 0x846ca68bu;
            return value ^ (value >> 16);
        }

        float Unit(std::uint32_t value) { return float(Hash(value) >> 8) / 16777216.f; }

        glm::vec3 SignedVector(std::uint32_t key)
        {
            return 2.f * glm::vec3(Unit(key), Unit(key + 1), Unit(key + 2)) - 1.f;
        }
    }

    bool ParticleEmitterComponent::operator==(const ParticleEmitterComponent& other) const
    {
        return particlesPerSource == other.particlesPerSource && seed == other.seed && faceCamera == other.faceCamera &&
               preserveParticleOrder == other.preserveParticleOrder &&
            lifetime == other.lifetime && playbackRate == other.playbackRate && startTime == other.startTime &&
            spawnExtent == other.spawnExtent && velocity == other.velocity && velocitySpread == other.velocitySpread &&
            acceleration == other.acceleration && startScale == other.startScale && endScale == other.endScale &&
            spinDegreesPerSecond == other.spinDegreesPerSecond && fadeIn == other.fadeIn && fadeOut == other.fadeOut;
    }

    bool ParticleEmitterComponent::IsValid(std::size_t sourceCount) const
    {
        const auto bounded = [](glm::vec3 v) { return glm::all(glm::lessThanEqual(glm::abs(v), glm::vec3(1.e6f))); };
        return particlesPerSource > 0 && sourceCount > 0 && sourceCount <= MaxParticles / particlesPerSource &&
            lifetime >= .001f && lifetime <= 86400.f && playbackRate >= 0.f && playbackRate <= 1000.f &&
            startTime >= 0.f && std::isfinite(startTime) &&
            bounded(spawnExtent) && glm::all(glm::greaterThanEqual(spawnExtent, glm::vec3(0.f))) &&
            bounded(velocity) && bounded(velocitySpread) && glm::all(glm::greaterThanEqual(velocitySpread, glm::vec3(0.f))) &&
            bounded(acceleration) && startScale >= 0.f && startScale <= 1.e6f && endScale >= 0.f && endScale <= 1.e6f &&
            std::abs(spinDegreesPerSecond) <= 1.e6f && fadeIn >= 0.f && fadeOut >= 0.f && fadeIn + fadeOut <= 1.f;
    }

    ParticleSample ParticleEmitterComponent::Sample(double worldSeconds, std::uint32_t index) const
    {
        const auto source = Hash(seed ^ Hash(index / particlesPerSource));
        const double phase = (double(index % particlesPerSource) + Unit(source)) / particlesPerSource;
        const double cycles = Cycles(worldSeconds) + phase;
        const double generation = std::floor(cycles);
        const auto key = Hash(source ^ Hash(index) ^ Hash(static_cast<std::uint32_t>(std::fmod(generation, 4294967296.0))));
        const float age = static_cast<float>(cycles - generation);
        const float seconds = age * lifetime;
        const glm::vec3 origin = spawnExtent * SignedVector(key);
        const glm::vec3 speed = velocity + velocitySpread * SignedVector(key + 3);
        const float enter = fadeIn > 0.f ? glm::smoothstep(0.f, fadeIn, age) : 1.f;
        const float exit = fadeOut > 0.f ? glm::smoothstep(0.f, fadeOut, 1.f - age) : 1.f;
        return {origin + seconds * (speed + .5f * seconds * acceleration), glm::mix(startScale, endScale, age),
                spinDegreesPerSecond * seconds, {seconds, age, enter * exit, Unit(key + 6)}};
    }
}
