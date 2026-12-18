#include "SceneRenderDetails.h"

namespace MIKU::Inspector
{
    void DrawParticleEmitter(InspectorGroup<ParticleEmitterComponent>& group)
    {
        if (group.targets.size() != 1)
        {
            ImGui::TextDisabled("Select one emitter to edit its simulation.");
            return;
        }
        const auto* mesh = group.registry.GetMesh(group.targets.front());
        if (!mesh) { ImGui::TextDisabled("A mesh is required for particle geometry."); return; }
        auto& p = group.primary;
        ImGui::TextDisabled("Sources %zu   Particles %zu", mesh->InstanceCount(), mesh->InstanceCount() * p.particlesPerSource);
        if (!ImGui::TreeNodeEx("Emission and motion", ImGuiTreeNodeFlags_DefaultOpen)) { return; }
        if (BeginProperties("Emitter properties"))
        {
            constexpr auto clamp = ImGuiSliderFlags_AlwaysClamp;
            const auto scalar = [&](const char* label, float& value, float low, float high, float step = .01f) {
                Property(label);
                ImGui::PushID(label);
                // Equal drag limits mean unbounded input to ImGui. A full-length fade can leave no time for the other fade.
                ImGui::BeginDisabled(high <= low);
                group.edited |= ImGui::DragFloat("##Value", &value, step, low, high, "%.3f", clamp);
                ImGui::EndDisabled();
                ImGui::PopID();
            };
            const auto vector = [&](const char* label, glm::vec3& value, float low) {
                Property(label);
                ImGui::PushID(label);
                group.edited |= ImGui::DragFloat3("##Value", &value.x, .005f, low, 1.e6f, "%.3f", clamp);
                ImGui::PopID();
            };
            Property("Per source");
            const uint32 minimum = 1, maximum = static_cast<uint32>(ParticleEmitterComponent::MaxParticles / mesh->InstanceCount());
            ImGui::BeginDisabled(maximum <= minimum);
            group.edited |= ImGui::DragScalar("##Copies", ImGuiDataType_U32, &p.particlesPerSource, 1.f, &minimum, &maximum, "%u", clamp);
            ImGui::EndDisabled();
            Property("Random seed");
            group.edited |= ImGui::InputScalar("##Seed", ImGuiDataType_U32, &p.seed);
            Property("Face camera", "Align the XY plane per view. Only local roll is used. Shadow casting is disabled.");
            group.edited |= ImGui::Checkbox("##FaceCamera", &p.faceCamera);
            Property("Preserve particle order", "Draw instances in source order as one translucent layer. Use a separate sort priority for each layer.");
            group.edited |= ImGui::Checkbox("##PreserveParticleOrder", &p.preserveParticleOrder);
            scalar("Lifetime (s)", p.lifetime, .001f, 86400.f);
            scalar("Playback rate", p.playbackRate, 0.f, 1000.f);
            ImGui::SetItemTooltip("Set to zero to hold the effect at Start time.");
            scalar("Start time (s)", p.startTime, 0.f, 1.e8f);
            vector("Spawn extent (m)", p.spawnExtent, 0.f);
            vector("Velocity (m/s)", p.velocity, -1.e6f);
            vector("Spread (m/s)", p.velocitySpread, 0.f);
            vector("Acceleration (m/s²)", p.acceleration, -1.e6f);
            scalar("Start scale", p.startScale, 0.f, 1.e6f);
            scalar("End scale", p.endScale, 0.f, 1.e6f);
            scalar("Spin (°/s)", p.spinDegreesPerSecond, -1.e6f, 1.e6f, .2f);
            scalar("Fade in (fraction)", p.fadeIn, 0.f, 1.f - p.fadeOut);
            scalar("Fade out (fraction)", p.fadeOut, 0.f, 1.f - p.fadeIn);
            ImGui::EndTable();
        }
        ImGui::TreePop();
    }
}
