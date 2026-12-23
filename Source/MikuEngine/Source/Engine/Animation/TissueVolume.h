#pragma once
#include "SecondaryMotion.h"
#include <array>

namespace MIKU
{
    struct MeshSkinning;
    struct SkeletalMeshPose;

    // A material-space cage per active tissue group. The deep face follows the
    // clean animated anatomy. No vertex state survives a discontinuous seek.
    class TissueVolume
    {
    public:
        void Bind(const MeshSkinning& skin, const MotionSpring& spring);
        void Reset();
        void SetDisplayLimit(float weight, glm::vec3 limited);
        void Step(MotionSolver method, const MotionSpring& spring, const glm::mat3& axes,
                  const std::vector<glm::mat4>& globals, const std::vector<MotionCollider>& colliders,
                  glm::vec3 acceleration, glm::vec3 reaction, float dt, SecondaryMotionDebug* debug);
        void Apply(SkeletalMeshPose& pose, const std::vector<glm::mat4>& clean,
                   std::vector<std::uint32_t>& dirty, float weight) const;
        glm::vec3 outer{}, inner{};
        float volumeError = 0.f;
        unsigned contacts = 0;
        unsigned Elements() const { return static_cast<unsigned>(elements.size()); }

    private:
        using Vec = glm::vec3;
        using Mat = glm::mat3;
        using Index = std::uint32_t;
        struct Incident { Index element, local; };
        struct Node
        {
            Vec rest{}, x{}, previous{}, target{}, velocity{};
            float mass = 0.f;
            std::vector<Incident> adjacent;
        };
        struct Tet
        {
            std::array<Index, 4> index;
            std::array<Vec, 4> grad;
            float volume, lambda[2]{};
        };
        struct Surface
        {
            Index vertex, tet;
            glm::vec4 bary;
            glm::vec2 weights;
            Vec derivative;
        };
        struct Barrier { Index node; Vec normal; float gap; };
        static constexpr Index Plane = 9;
        static constexpr Index TetCount = 2 * 2 * 3 * 6;
        std::array<Index, 2> joints{};
        std::array<Node, 4 * Plane> nodes;
        std::vector<Tet> elements;
        std::vector<Surface> skinPoints;
        std::vector<Index> blocks;
        std::vector<Barrier> barriers;
        Mat basis{1.f};
        float depth = 0.f, shear = 0.f, bulk = 0.f, displayScale = 0.f;
        Mat Gradient(const Tet& t) const;
        void ProjectXPBD(float h);
        void ProjectVBD(float h, bool reverse);
    };
}
