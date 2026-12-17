#include "mikupch.h"
#include "Components.h"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <cmath>

namespace MIKU
{
    glm::mat4 TransformComponent::GetRelativeTransform() const
    {
        const glm::mat4 rotation = glm::mat4_cast(glm::quat(glm::radians(rotationDegrees)));
        return glm::scale(glm::translate(glm::mat4(1.0f), position) * rotation, scale);
    }

    glm::vec3 TransformComponent::RotateDirection(const glm::vec3& direction) const
    {
        return glm::quat(glm::radians(rotationDegrees)) * direction;
    }

    bool CameraComponent::HasValidProjection() const
    {
        return verticalFovDegrees > 0.0f && verticalFovDegrees < 180.0f && nearClip > 0.0f &&
               farClip > nearClip && std::isfinite(farClip) && std::isfinite(projectionOffset.x) && std::isfinite(projectionOffset.y);
    }
}
