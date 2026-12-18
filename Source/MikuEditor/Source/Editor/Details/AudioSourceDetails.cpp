#include "SceneRenderDetails.h"
#include "Engine/World/World.h"
#include "Framework/UI/AssetDragDrop.h"
#include "Editor/Scene/ScenePanelWidgets.h"
#include <algorithm>
#include <set>

namespace MIKU::Inspector
{
    void DrawAudioSource(InspectorGroup<AudioSourceComponent>& group, SceneEntity entity, const InspectorAssets& assets,
                         std::string& filter, std::string& error)
    {
        if (!BeginProperties("Audio properties")) { return; }
        using Source = AudioSourceComponent;
        auto& source = group.primary;
        World* world = assets.world;
        const auto stop = [&]() {
            if (world) { for (auto id : group.targets) { world->StopAudio(id); } }
            error.clear();
        };
        auto assign = [&](const std::string& path) {
            group.Set(&Source::library, path);
            group.Set(&Source::clip, std::string{});
            filter.clear();
            stop();
        };
        if (group.Shows("Library") || group.Shows("Voice"))
        {
            Property("Library", "Select a voice library or drop a .voices or .wav file here.");
            const std::string label = source.library.empty() ? "None" : std::filesystem::u8path(source.library).filename().u8string();
            if (ImGui::BeginCombo("##AudioAsset", label.c_str()))
            {
                if (ImGui::Selectable("None", source.library.empty())) { assign({}); }
                if (assets.selection.listVoiceLibraries)
                {
                    for (const auto& path : assets.selection.listVoiceLibraries())
                    {
                        const std::string key = path.generic_u8string();
                        if (ImGui::Selectable(key.c_str(), source.library == key)) { assign(key); }
                    }
                }
                ImGui::EndCombo();
            }
            const auto dropped = AcceptAssetDrop(AudioAssetPayloadType);
            if (!dropped.empty()) { assign(dropped); }
        }

        const bool single = world && group.targets.size() == 1;
        std::string loadError;
        const AudioLibrary* library = single && !source.library.empty() ? world->GetAudioLibrary(entity, &loadError) : nullptr;
        const AudioClip* clip = library ? library->Find(source.clip) : nullptr;
        auto select = [&](const AudioClip& value) {
            if (clip == &value) { return; }
            const bool playing = world->GetAudioPlayback(entity).playing;
            group.Set(&Source::clip, value.id);
            clip = &value;
            stop();
            if (playing) { world->PlayAudio(entity, &error); }
        };
        if (library && !library->clips.empty() && !library->clips.front().id.empty())
        {
            const auto& current = clip ? *clip : library->clips.front();
            if (group.Shows("Language") || group.Shows("Voice"))
            {
                Property("Language");
                if (ImGui::BeginCombo("##Locale", current.locale.c_str()))
                {
                    std::set<std::string> locales;
                    for (const auto& value : library->clips)
                    {
                        if (!locales.insert(value.locale).second) { continue; }
                        if (ImGui::Selectable(value.locale.c_str(), current.locale == value.locale))
                        {
                            const auto match = std::find_if(library->clips.begin(), library->clips.end(), [&](const auto& candidate) {
                                return candidate.locale == value.locale && candidate.name == current.name;
                            });
                            select(match != library->clips.end() ? *match : value);
                            filter.clear();
                        }
                    }
                    ImGui::EndCombo();
                }
            }
            if (group.Shows("Clip") || group.Shows("Voice"))
            {
                Property("Clip");
                if (ImGui::BeginCombo("##Voice", clip ? clip->name.c_str() : "Missing clip", ImGuiComboFlags_HeightLarge))
                {
                    ScenePanelWidgets::DrawSearchField("##VoiceFilter", "Search clips", filter);
                    const auto& locale = clip ? clip->locale : current.locale;
                    for (const auto& value : library->clips)
                    {
                        if (value.locale != locale || (!Matches(value.name.c_str(), filter) && !Matches(value.id.c_str(), filter))) { continue; }
                        ImGui::PushID(value.id.c_str());
                        if (ImGui::Selectable(value.name.c_str(), &value == clip)) { select(value); }
                        ImGui::SetItemTooltip("%s", value.file.c_str());
                        ImGui::PopID();
                    }
                    ImGui::EndCombo();
                }
            }
        }
        if (clip && (group.Shows("Playback") || group.Shows("Play") || group.Shows("Voice") || group.Shows("Clip")))
        {
            Property("Playback");
            const auto state = world->GetAudioPlayback(entity);
            if (ImGui::Button(state.paused ? "Resume" : state.playing ? "Pause" : "Play"))
            {
                if (state.playing) { world->PauseAudio(entity); }
                else { world->PlayAudio(entity, &error); }
            }
            ImGui::SameLine();
            ImGui::BeginDisabled(!state.playing && !state.paused);
            if (ImGui::Button("Stop")) { stop(); }
            ImGui::EndDisabled();
            if (assets.reveal)
            {
                ImGui::SameLine();
                if (EditorIcons::ToolButton("RevealClip", EditorIcons::Icon::Browse, nullptr, "Find WAV in Content Browser"))
                { assets.reveal(std::filesystem::u8path(clip->file)); }
            }
            if (state.duration > 0.f)
            {
                char progress[64];
                ImFormatString(progress, IM_ARRAYSIZE(progress), "%.1f / %.1f s", state.seconds, state.duration);
                ImGui::ProgressBar(state.seconds / state.duration, {-1.f, ImGui::GetTextLineHeight()}, progress);
            }
        }
        if (!loadError.empty() || !error.empty() || (library && !clip))
        {
            Property("Audio");
            ImGui::TextWrapped("%s", !loadError.empty() ? loadError.c_str() :
                !error.empty() ? error.c_str() : "Choose an available clip.");
        }
        if (group.Shows("Volume"))
        {
            Property("Volume");
            float volume = source.volume;
            if (ImGui::SliderFloat("##Volume", &volume, 0.f, 1.f, "%.2f", ImGuiSliderFlags_AlwaysClamp))
            { group.Set(&Source::volume, volume); }
        }
        const auto toggle = [&](const char* label, bool Source::*member) {
            if (!group.Shows(label)) { return; }
            Property(label);
            bool value = source.*member;
            ImGui::PushID(label);
            if (ImGui::Checkbox("##Value", &value)) { group.Set(member, value); }
            ImGui::PopID();
        };
        toggle("Loop", &Source::loop);
        toggle("Autoplay", &Source::autoplay);
        ImGui::EndTable();
    }
}
