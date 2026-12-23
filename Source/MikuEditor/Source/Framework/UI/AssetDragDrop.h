#pragma once
#include <imgui.h>
#include <cstring>
#include <string>

namespace MIKU
{
    inline constexpr char MeshAssetPayloadType[] = "MIKU_MESH_ASSET";
    inline constexpr char PostProcessMaterialPayloadType[] = "MIKU_POST_MATERIAL";
    inline constexpr char MaterialAssetPayloadType[] = "MIKU_MATERIAL_ASSET";
    inline constexpr char ShaderAssetPayloadType[] = "MIKU_SHADER_ASSET";
    inline constexpr char BufferAssetPayloadType[] = "MIKU_BUFFER_ASSET";
    inline constexpr char TextureAssetPayloadType[] = "MIKU_TEXTURE_ASSET";
    inline constexpr char AudioAssetPayloadType[] = "MIKU_AUDIO_ASSET";
    inline constexpr char AnimationAssetPayloadType[] = "MIKU_ANIMATION_ASSET";
    inline constexpr char MotionPresetPayloadType[] = "MIKU_MOTION_PRESET";

    inline void DrawAssetDragSource(const char* type, const std::string& key, const char* label)
    {
        if (!ImGui::BeginDragDropSource()) { return; }
        ImGui::SetDragDropPayload(type, key.c_str(), key.size() + 1, ImGuiCond_Once);
        ImGui::TextUnformatted(label);
        ImGui::EndDragDropSource();
    }

    inline std::string AcceptAssetDrop(const char* type)
    {
        std::string key;
        if (ImGui::BeginDragDropTarget())
        {
            const ImGuiPayload* payload = ImGui::AcceptDragDropPayload(type);
            if (payload && payload->IsDelivery() && payload->DataSize > 1)
            {
                const char* bytes = static_cast<const char*>(payload->Data);
                if (std::memchr(bytes, '\0', payload->DataSize) == bytes + payload->DataSize - 1)
                { key.assign(bytes, payload->DataSize - 1); }
            }
            ImGui::EndDragDropTarget();
        }
        return key;
    }

    inline std::string AcceptMeshDrop() { return AcceptAssetDrop(MeshAssetPayloadType); }
    inline std::string AcceptShaderDrop() { return AcceptAssetDrop(ShaderAssetPayloadType); }
}
