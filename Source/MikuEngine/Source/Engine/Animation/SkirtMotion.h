#pragma once
#include "SecondaryMotion.h"
#include <nlohmann/json.hpp>

namespace MIKU
{
    struct BonePose;
    struct MeshSkinning;

    struct SkirtRig
    {
        enum class Kind { Stretch, Horizontal, Shear, Bend };
        struct Edge
        {
            std::uint32_t a, b;
            Kind kind;
        };

        // Nodes and edges use compact particle indices. Only real bones go in
        // joints, which is used for authored track detection and pose writes.
        static constexpr std::uint32_t Missing = UINT32_MAX;
        struct Node
        {
            std::uint32_t joint, parent, row;
            std::uint32_t child = Missing;
            glm::vec3 tip{}; // Terminal fabric point in its parent bone's frame.
            float depth = 0.f; // Normalized distance down a free strip.
        };
        std::vector<Node> nodes;
        std::vector<std::uint32_t> joints;
        std::vector<float> inverseMass, swing;
        std::vector<Edge> edges;
        std::uint32_t mask = 0;
        unsigned columns = 0;
        MotionTuning tuning;

        void Load(const nlohmann::json& item, const MeshSkinning& skin);
    };

    class SkirtMotionSolver
    {
    public:
        void Step(const SkirtRig& rig, const std::vector<MotionCollider>& colliders,
                  const MeshSkinning& skin, const std::vector<glm::mat4>& globals,
                  const glm::mat4& entityToWorld, float dt, unsigned iterations,
                  std::vector<BonePose>& offsets, SecondaryMotionDebug* debug);

    private:
        struct Particle
        {
            glm::vec3 anchor{}, travel{}, offset{}, velocity{};
            glm::vec3 base{}, position{};
            bool hit = false;
        };
        struct Constraint { float length, lambda; glm::vec3 bendLambda{}; };
        struct Capsule { glm::vec3 a, b; float radius; std::size_t index; };

        std::vector<Particle> particles;
        std::vector<Constraint> constraints;
        std::vector<Capsule> capsules;
    };
}
