#include "Editor/Animation/AnimationEditor.h"
#include "AnimationAssignmentCases.h"
#include "Editor/Animation/AnimationPreviewMode.h"
#include "Editor/ContentBrowser/AssetBrowser.h"
#include "Framework/UI/AssetDragDrop.h"
#include "Framework/UI/BoneDisplayName.h"
#include "Editor/Document/EditorSceneDocument.h"
#include "Editor/Workspace/EditorSession.h"
#include "Engine/AssetManagement/RuntimeAssetDatabase.h"
#include "Engine/Core/MikuEngine.h"
#include "Rendering/Renderer/Renderer.h"
#include "Engine/Project/ProjectDescriptor.h"
#include "Engine/World/World.h"
#include "Foundation/Log/Log.h"
#include "Editor/Animation/AnimationPreview.h"
#include "Editor/Viewport/EditorViewport.h"
#include "Framework/Presentation/ImGuiRenderer.h"
#include "Rendering/RenderBackend/RenderBackendInterface.h"
#include "Rendering/Renderer/Resources/RenderTarget.h"
#include <GLFW/glfw3.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace
{
    using namespace MIKU;
    namespace fs = std::filesystem;

    void Require(bool condition, const std::string& message)
    {
        if (condition) { return; }
        std::fprintf(stderr, "Animation panel test failed: %s\n", message.c_str());
        std::exit(EXIT_FAILURE);
    }

    std::vector<uint32> ReadPreview(RenderBackend& backend, const RenderTarget& texture)
    {
        // The offscreen image shown in the panel must be the texture that contains the posed character.
        void* pixels = nullptr;
        backend.GetTextureReadbackData(texture.GetHandle(), &pixels, RenderBackendResourceState::ShaderResource);
        Require(pixels != nullptr, "read the character viewport");
        const size_t count = size_t(texture.GetWidth()) * texture.GetHeight();
        std::vector<uint32> image(count);
        std::memcpy(image.data(), pixels, count * sizeof(uint32));
        return image;
    }

    bool DisplaysTexture(ImTextureRef texture)
    {
        for (const ImDrawList* list : ImGui::GetDrawData()->CmdLists)
        {
            for (const ImDrawCmd& command : list->CmdBuffer)
            {
                if (command.ElemCount && !command.TexRef._TexData && command.TexRef.GetTexID() == texture.GetTexID())
                { return true; }
            }
        }
        return false;
    }

    bool SameWindowRect(const ImRect& first, const ImRect& second)
    {
        return std::abs(first.Min.x - second.Min.x) <= 1.f && std::abs(first.Min.y - second.Min.y) <= 1.f &&
               std::abs(first.Max.x - second.Max.x) <= 1.f && std::abs(first.Max.y - second.Max.y) <= 1.f;
    }

    template<class DrawFrame>
    void ClickWindowSizeButton(ImGuiWindow* window, DrawFrame& draw)
    {
        const ImGuiID button = window->GetID("###AnimationWindowSize");
        ImVec2 center;
        if (window->DockIsActive)
        {
            ImGuiTabBar* bar = window->DockNode->TabBar;
            ImGuiTabItem* item = bar ? ImGui::TabBarFindTabByID(bar, button) : nullptr;
            Require(item && item->Width > 0.f && (item->Flags & ImGuiTabItemFlags_Trailing),
                    "the docked maximize button uses the right end of the tab strip");
            center = {bar->BarRect.Min.x + item->Offset + item->Width * .5f, bar->BarRect.GetCenter().y};
        }
        else
        {
            draw(window, button);
            const ImGuiContext& context = *ImGui::GetCurrentContext();
            Require(context.NavId == button && context.NavIdIsAlive, "the animation size button is accessible");
            const ImRect bounds = ImGui::WindowRectRelToAbs(window, window->NavRectRel[context.NavLayer]);
            center = bounds.GetCenter();
            const ImRect title = window->TitleBarRect();
            const float closeLeft = title.Max.x - window->WindowBorderSize - context.Style.FramePadding.x - bounds.GetWidth();
            Require(std::abs(center.y - title.GetCenter().y) <= 1.f &&
                    std::abs(bounds.Max.x + context.Style.ItemInnerSpacing.x - closeLeft) <= 1.f,
                    "maximize and restore are aligned immediately to the left of close");
        }
        Require(window->Rect().Contains(center), "the size button is visible inside its window");
        ImGuiIO& io = ImGui::GetIO();
        io.AddMousePosEvent(center.x, center.y);
        draw();
        Require(ImGui::GetHoveredID() == button, "the animation size button receives mouse input");
        io.AddMouseButtonEvent(ImGuiMouseButton_Left, true);
        draw();
        io.AddMouseButtonEvent(ImGuiMouseButton_Left, false);
        draw();
        draw();
    }

    template<class DrawFrame>
    void CheckPreviewResize(ImGuiWindow* window, DrawFrame& draw, const ImRect& previewRect, const AnimationPreview& viewport)
    {
        ImGuiIO& io = ImGui::GetIO();
        const ImRect windowRect = window->Rect();
        const ImVec2 initial = previewRect.GetSize();
        const float halfGap = std::ceil(ImGui::GetFontSize() * .55f) * .5f;
        for (ImGuiAxis axis : {ImGuiAxis_X, ImGuiAxis_Y})
        {
            const auto edge = [&]() {
                ImVec2 point = previewRect.GetCenter();
                point[axis] = previewRect.Max[axis] + halfGap;
                return point;
            };
            const auto pixels = [&]() {
                const auto* image = viewport.GetDisplayTexture();
                return axis == ImGuiAxis_X ? image->GetWidth() : image->GetHeight();
            };
            const auto before = pixels();
            ImVec2 pos = edge();
            io.AddMousePosEvent(pos.x, pos.y);
            draw();
            const ImGuiID id = window->GetID(axis == ImGuiAxis_X ? "##AnimationPreviewWidth" : "##AnimationPreviewHeight");
            Require(ImGui::GetHoveredID() == id, "the preview edge receives mouse input");
            io.AddMouseButtonEvent(ImGuiMouseButton_Left, true);
            draw();
            const float delta = axis == ImGuiAxis_X ? 42.f : -24.f;
            pos[axis] += delta;
            io.AddMousePosEvent(pos.x, pos.y);
            draw();
            io.AddMouseButtonEvent(ImGuiMouseButton_Left, false);
            draw();
            draw();
            Require(std::abs(previewRect.GetSize()[axis] - initial[axis] - delta) <= 2.f &&
                    (axis == ImGuiAxis_X ? pixels() > before : pixels() < before) && SameWindowRect(windowRect, window->Rect()),
                    "dragging a preview edge resizes the image and render target without moving the window");
            pos = edge();
            io.AddMousePosEvent(pos.x, pos.y);
            draw();
            for (int i = 0; i < 2; ++i)
            {
                io.AddMouseButtonEvent(ImGuiMouseButton_Left, true);
                draw();
                io.AddMouseButtonEvent(ImGuiMouseButton_Left, false);
                draw();
            }
            draw();
            Require(std::abs(previewRect.GetSize()[axis] - initial[axis]) <= 1.f && pixels() == before,
                    "double-click restores the default preview extent");
        }
        std::fprintf(stderr, "Verified preview edge drags, render target resizing and double-click reset\n");
    }

    template<class DrawFrame>
    void CheckRulerScrubbing(ImGuiWindow* window, DrawFrame& draw, World& world, SceneEntity entity,
                            const AnimationFrameGrid& grid, const BoneTrack* track)
    {
        const ImGuiID ruler = window->GetID("##Playhead");
        draw(window, ruler);
        Require(ImGui::GetCurrentContext()->NavId == ruler && ImGui::GetCurrentContext()->NavIdIsAlive,
                "locate the focusable animation ruler");
        ImRect bounds = ImGui::WindowRectRelToAbs(window, window->NavRectRel[ImGuiNavLayer_Main]);
        ImGui::ScrollToRect(window, bounds, ImGuiScrollFlags_KeepVisibleEdgeY);
        draw(window, ruler);
        bounds = ImGui::WindowRectRelToAbs(window, window->NavRectRel[ImGuiNavLayer_Main]);
        const ImVec2 center = bounds.GetCenter();
        const float rulerY = bounds.Min.y + bounds.GetHeight() * .25f;
        Require(window->InnerClipRect.Contains({center.x, rulerY}), "the ruler is visible in the animation panel");

        ImGuiIO& io = ImGui::GetIO();
        world.SetAnimationTime(entity, 0.f);
        world.SetAnimationPlaying(entity, true);
        io.AddMousePosEvent(center.x, rulerY);
        draw();
        io.AddMouseButtonEvent(ImGuiMouseButton_Left, true);
        draw();
        const float halfway = world.GetAnimationTime(entity);
        Require(!world.IsAnimationPlaying(entity) && halfway == grid.Time(grid.Nearest(halfway)) &&
                std::abs(halfway - grid.duration * .5f) <= 1.f / grid.rate,
                "clicking the ruler pauses playback and seeks to a displayed frame");
        io.AddMousePosEvent(bounds.Max.x + 1.f, rulerY);
        draw();
        Require(world.GetAnimationTime(entity) == grid.duration, "drag past the end and stop on the exact clip endpoint");
        io.AddMousePosEvent(bounds.Min.x - 1.f, rulerY);
        draw();
        io.AddMouseButtonEvent(ImGuiMouseButton_Left, false);
        draw();
        Require(world.GetAnimationTime(entity) == 0.f && !world.IsAnimationPlaying(entity),
                "drag back to frame zero and keep the preview paused after release");
        if (track)
        {
            // Baked VMD tracks have samples between source frames. A diamond must seek
            // to the sample itself even while the source-frame snap option is enabled.
            for (const BoneKeyframe& key : track->keys)
            {
                const float fraction = key.time / grid.duration;
                if (std::abs(fraction - .5f) > .025f || key.time == grid.Time(grid.Nearest(key.time))) { continue; }
                const float keyX = bounds.Min.x + bounds.GetWidth() * fraction;
                io.AddMousePosEvent(keyX, bounds.Max.y - bounds.GetHeight() * .22f);
                draw();
                io.AddMouseButtonEvent(ImGuiMouseButton_Left, true);
                draw();
                io.AddMouseButtonEvent(ImGuiMouseButton_Left, false);
                draw();
                Require(world.GetAnimationTime(entity) == key.time, "click a baked key diamond at its exact subframe time");
                break;
            }
        }
        ImGui::SetScrollY(window, 0.f);
        draw();
    }

    void CheckViewportRedraw(Renderer& renderer)
    {
        World world("Viewport redraw", renderer.GetResources());
        EditorViewport viewport;
        RenderTarget target;
        const auto draw = [&](bool realtime = false) {
            Require(MikuEngine::GetInstance()->BeginFrame(), "start redraw test");
            Require(renderer.ResizeSceneTarget(target, 320, 180, "RedrawTest"), "prepare viewport target");
            world.SyncScene();
            uint64 calls = 0;
            const auto view = viewport.Draw(renderer, world, target, nullptr, SceneViewMode::Lit,
                                            SceneViewEnvironment::StudioWithGrid, realtime, &calls, realtime);
            Require(view.has_value() && MikuEngine::GetInstance()->EndFrame(), "draw test viewport");
            return calls;
        };
        Require(draw() && !draw(), "non-realtime viewport must reuse an unchanged image");
        viewport.camera.position.x += 1.f;
        Require(draw() && !draw(), "camera navigation must redraw the paused viewport once");
        auto& registry = world.GetEntityRegistry();
        auto* volume = registry.TryAdd<PostProcessVolumeComponent>(registry.CreateEntity("Exposure"));
        Require(volume != nullptr, "create unbound volume");
        volume->unbound = true;
        volume->settings.exposure = .8f;
        Require(draw() && !draw(), "post-process volume change must invalidate the paused viewport");
        volume->settings.exposure = .5f;
        Require(draw() && !draw(), "updating volume values must invalidate the paused viewport");
        Require(draw(true) && draw(true), "realtime mode must submit each frame");
        Require(draw() && !draw(), "realtime renders must invalidate a previously cached frame");
    }

    void ExercisePanel(GLFWwindow* hiddenWindow, const ProjectDescriptor& project, const fs::path& scene)
    {
        Renderer& renderer = *MikuEngine::GetInstance()->GetSubsystem<Renderer>();
        CheckViewportRedraw(renderer);
        ImGuiRenderer uiRenderer(hiddenWindow, renderer, 2, RenderBackendTextureFormat::R8G8B8A8Unorm);
        Require(uiRenderer.IsReady(), "initialize UI renderer");
        ImGuiIO& io = ImGui::GetIO();
        io.ConfigFlags &= ~ImGuiConfigFlags_ViewportsEnable;
        RuntimeAssetDatabase assets;
        World world("Animation panel regression", renderer.GetResources());
        EditorSceneDocument document(world, assets, project.contentDirectory, {}, project.rootDirectory);
        Require(document.OpenWorld(scene), document.GetLastError());
        EditorSession session;
        AssetBrowser browser(project.contentDirectory, uiRenderer, renderer, document, session, nullptr);
        AnimationEditor panel(world, document, browser, nullptr);
        AnimationPreview viewport(world, renderer, uiRenderer);

        SceneEntity selected = NullSceneEntity;
        SceneEntity displayed = NullSceneEntity;
        AnimationPreviewMode previewMode = AnimationPreviewMode::Character;
        std::string selectedBone;
        int viewportVertices = 0;
        std::vector<float> overlayPositions;
        ImGuiID viewPicker = 0;
        ImGuiID trackTable = 0;
        ImGuiID compactDock = 0;
        ImGuiWindow* previewWindow = nullptr;
        ImRect previewRect;
        bool dockCompactPanel = false;
        SceneEntity assignmentTarget = NullSceneEntity;
        ImGuiID assignmentPicker = 0;
        ImVec2 clipSource, clipDestination;
        std::string draggedClip;
        bool assignmentChanged = false;
        const auto draw = [&](ImGuiWindow* focus = nullptr, ImGuiID item = 0, bool expectSceneEdit = false) {
            Require(MikuEngine::GetInstance()->BeginFrame(), "begin editor frame");
            uiRenderer.BeginFrame();
            if (focus)
            {
                ImGui::FocusWindow(focus);
                ImGui::SetFocusID(item, focus);
            }
            if (dockCompactPanel)
            {
                ImGui::SetNextWindowPos({10.f, 10.f});
                ImGui::SetNextWindowSize({425.f, 178.f});
                ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {0.f, 0.f});
                ImGui::Begin("##Compact dock host", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoDocking);
                if (!compactDock)
                {
                    compactDock = ImGui::GetID("Character dock");
                    ImGui::DockBuilderAddNode(compactDock, ImGuiDockNodeFlags_DockSpace);
                    ImGui::DockBuilderSetNodeSize(compactDock, {425.f, 178.f});
                    ImGui::DockBuilderDockWindow("Animation", compactDock);
                    ImGui::DockBuilderFinish(compactDock);
                }
                ImGui::DockSpace(compactDock, {425.f, 178.f});
                ImGui::End();
                ImGui::PopStyleVar();
            }
            ImGui::LogToBuffer(0);
            if (assignmentTarget != NullSceneEntity)
            {
                ImGui::SetNextWindowPos({465.f, 15.f});
                ImGui::SetNextWindowSize({620.f, 112.f});
                ImGui::Begin("Animation assignment", nullptr, ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoDocking);
                assignmentPicker = ImGui::GetID("##AssignedAnimation");
                ImGui::SetNextItemWidth(-60.f);
                assignmentChanged = panel.DrawAssignment(assignmentTarget);
                clipDestination = ImRect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax()).GetCenter();
                ImGui::Button("Drag animation");
                clipSource = ImRect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax()).GetCenter();
                DrawAssetDragSource(AnimationAssetPayloadType, draggedClip, draggedClip.c_str());
                ImGui::End();
            }
            displayed = NullSceneEntity;
            previewWindow = nullptr;
            ImDrawList* previewList = nullptr;
            const bool changed = panel.Draw(selected, [&](SceneEntity entity, ImVec2 size, AnimationPreviewMode mode, const std::string& bone) {
                Require(!previewWindow, "only one character viewport is drawn per frame");
                previewWindow = ImGui::GetCurrentWindow();
                displayed = entity;
                previewMode = mode;
                selectedBone = bone;
                viewPicker = ImGui::GetID("View##AnimationPreviewMode");
                trackTable = ImGui::GetID("##BoundTracks");
                previewList = ImGui::GetWindowDrawList();
                const int before = previewList->VtxBuffer.Size;
                viewport.Draw(entity, size, mode, bone);
                previewRect = ImRect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
                viewportVertices = previewList->VtxBuffer.Size - before;
            });
            Require(changed == expectSceneEdit, "only edits to the assigned character's properties mark the scene changed");
            std::string text = ImGui::GetCurrentContext()->LogBuffer.c_str();
            ImGui::LogFinish();
            const int beforeOverlay = previewList ? previewList->VtxBuffer.Size : 0;
            Require(viewport.Render(), "render character preview");
            overlayPositions.clear();
            if (previewList)
            {
                viewportVertices += previewList->VtxBuffer.Size - beforeOverlay;
                for (int i = beforeOverlay; i < previewList->VtxBuffer.Size; ++i)
                {
                    const ImVec2 position = previewList->VtxBuffer[i].pos;
                    overlayPositions.push_back(position.x);
                    overlayPositions.push_back(position.y);
                }
            }
            ImGui::Render();
            Require(MikuEngine::GetInstance()->EndFrame(), "finish editor frame");
            return text;
        };
        const auto selectView = [&](const char* label) {
            ImGui::ActivateItemByID(viewPicker);
            draw();
            const ImVector<ImGuiPopupData>& popups = ImGui::GetCurrentContext()->OpenPopupStack;
            Require(!popups.empty() && popups.back().Window, "open the character view mode picker");
            ImGui::ActivateItemByID(popups.back().Window->GetID(label));
            draw();
            draw();
        };
        panel.Open();
        draw();
        draw();
        Require(displayed != NullSceneEntity && viewport.GetDisplayTexture(), "open on a character without selecting a scene entity");
        EntityRegistry& registry = world.GetEntityRegistry();
        SceneEntity firstTarget = NullSceneEntity;
        for (SceneEntity entity : registry.GetEntities())
        {
            const SkeletalMeshComponent* mesh = registry.TryGet<SkeletalMeshComponent>(entity);
            if (!mesh || mesh->animationClip.empty()) { continue; }
            if (firstTarget == NullSceneEntity) { firstTarget = entity; }
            selected = entity;
            AnimationClip clip;
            std::string error;
            const fs::path clipFile = project.contentDirectory / fs::u8path(mesh->animationClip);
            Require(clip.Load(clipFile, &error), error);
            const AnimationFrameGrid grid{clip.duration, clip.sourceFrameRate ? clip.sourceFrameRate : clip.sampleRate};
            Require(grid.LastFrame() >= 3, "choose a scene with clips of at least three frames");
            const std::string gridLabel = std::to_string(grid.LastFrame()) + "  (" + std::to_string(grid.rate) + " fps)";
            for (int i = 0; i < 3; ++i)
            {
                const std::string text = draw();
                Require(text.find(fs::u8path(mesh->animationClip).filename().u8string()) != std::string::npos &&
                        text.find("Frame") != std::string::npos && text.find(gridLabel) != std::string::npos,
                        "draw selected clip and frame controls");
            }
            Require(displayed == entity && viewport.GetDisplayTexture(), "preview follows the selected character");
            const RenderTarget& display = *viewport.GetDisplayTexture();
            Require(DisplaysTexture(uiRenderer.GetSceneImage(display)), "insert rendered character image into Animation");
            world.SetAnimationTime(entity, 0.f);
            draw();
            const std::vector<uint32> start = ReadPreview(*renderer.GetRenderBackend(), display);
            world.SetAnimationTime(entity, clip.duration * .5f);
            draw();
            const std::vector<uint32> middle = ReadPreview(*renderer.GetRenderBackend(), display);
            Require(start != middle, "the character's rendered pose changes when seeking");
            const int modelVertices = viewportVertices;
            selectView("Character + bones");
            Require(previewMode == AnimationPreviewMode::CharacterWithBones && !selectedBone.empty() && viewportVertices > modelVertices,
                    "show the selected skeleton on top of the moving character");
            selectView("Bones only");
            const std::vector<uint32> backdrop = ReadPreview(*renderer.GetRenderBackend(), display);
            const std::vector<float> middleSkeleton = overlayPositions;
            Require(previewMode == AnimationPreviewMode::BonesOnly && !middleSkeleton.empty() && backdrop != middle,
                    "bones-only view draws the rig and hides the character mesh");
            world.SetAnimationTime(entity, 0.f);
            draw();
            Require(ReadPreview(*renderer.GetRenderBackend(), display) == backdrop && overlayPositions != middleSkeleton,
                    "seeking in bones-only view changes the skeleton pose over the same empty backdrop");
            world.SetAnimationTime(entity, clip.duration * .5f);
            selectView("Character");
            Require(previewMode == AnimationPreviewMode::Character && viewportVertices == modelVertices &&
                    ReadPreview(*renderer.GetRenderBackend(), display) == middle, "restore the character mesh and hide the skeleton overlay");
            if (firstTarget != selected)
            {
                VisibilityComponent& other = *registry.TryGet<VisibilityComponent>(firstTarget);
                const bool visible = other.visible;
                other.visible = !visible;
                draw();
                Require(ReadPreview(*renderer.GetRenderBackend(), display) == middle,
                        "toggling another character's visibility changed the isolated preview");
                other.visible = visible;
            }
            ImGuiWindow* window = ImGui::FindWindowByName("Animation");
            Require(window && window->Active, "animation window remains active");
            const fs::file_time_type clipModified = fs::last_write_time(clipFile);
            const fs::file_time_type sceneModified = fs::last_write_time(scene);
            const bool autoPlay = mesh->animationAutoPlay;
            // Also exercise scrubbing and track selection when the mesh is hidden.
            const bool bonesOnly = entity != firstTarget;
            if (bonesOnly) { selectView("Bones only"); }
            const std::vector<BoneTrack>::const_iterator rulerTrack = std::find_if(clip.tracks.begin(), clip.tracks.end(),
                [&selectedBone](const BoneTrack& track) { return track.bone == selectedBone; });
            CheckRulerScrubbing(window, draw, world, entity, grid, rulerTrack == clip.tracks.end() ? nullptr : &*rulerTrack);
            if (bonesOnly)
            {
                Require(previewMode == AnimationPreviewMode::BonesOnly && !overlayPositions.empty(), "scrubbing keeps the bones-only view");
            }
            Require(!panel.IsDirty() && mesh->animationAutoPlay == autoPlay && fs::last_write_time(clipFile) == clipModified &&
                    fs::last_write_time(scene) == sceneModified, "scrubbing leaves clip and scene assets untouched");
            const ImGuiID frameInput = window->GetID("Frame");
            world.SetAnimationTime(entity, 0.f);
            ImGui::ActivateItemByID(frameInput);
            draw();
            io.AddInputCharactersUTF8("2");
            draw();
            io.AddKeyEvent(ImGuiKey_Enter, true);
            draw();
            io.AddKeyEvent(ImGuiKey_Enter, false);
            draw();
            Require(grid.Nearest(world.GetAnimationTime(entity)) == 2 && !world.IsAnimationPlaying(entity),
                    "typing a frame pauses playback and seeks");
            ImGui::ActivateItemByID(ImHashStr("+", 0, frameInput));
            draw();
            Require(grid.Nearest(world.GetAnimationTime(entity)) == 3, "step forward");
            ImGui::ActivateItemByID(ImHashStr("-", 0, frameInput));
            draw();
            Require(grid.Nearest(world.GetAnimationTime(entity)) == 2, "step backward");
            if (clip.tracks.size() > 1)
            {
                const int row = 1;
                const BoneTrack& track = clip.tracks[row];
                const CompiledAnimation* binding = world.GetBoundAnimation(entity);
                const MeshAssetInfo* info = world.GetAssetManager().FindMeshAsset(mesh->asset);
                Require(binding && info && binding->TargetBoneIndices().size() == clip.tracks.size(), "obtain the playable skeleton binding");
                const size_t joint = binding->TargetBoneIndices()[row];
                Require(joint < info->boneNames.size() && info->boneNames[joint] == track.bone, "second track drives its named skeleton joint");
                ImGuiTable* tracks = ImGui::TableFindByID(trackTable);
                Require(tracks && tracks->InnerWindow, "find the visible bone tracks");
                const ImGuiID item = ImHashStr("###BoneTrack", 0, ImHashData(&row, sizeof(row), trackTable));
                ImGui::FocusWindow(tracks->InnerWindow);
                ImGui::ActivateItemByID(item);
                draw();
                const std::string bindingsText = draw();
                const AnimationPreviewMode expected = bonesOnly ? AnimationPreviewMode::BonesOnly : AnimationPreviewMode::CharacterWithBones;
                Require(previewMode == expected && selectedBone == track.bone && !overlayPositions.empty(),
                        "selecting another track highlights its mapped bone in the active skeleton view");
                if (track.bone == u8"右ひじ")
                {
                    Require(bindingsText.find(u8"右肘") != std::string::npos && bindingsText.find(track.bone) == std::string::npos,
                            "show the Chinese elbow label while highlighting the original Japanese joint");
                    ImGui::SetScrollY(window, window->ScrollMax.y);
                    draw();
                    ImGui::ActivateItemByID(window->GetID("Bone"));
                    draw();
                    draw();
                    const ImVector<ImGuiPopupData>& popups = ImGui::GetCurrentContext()->OpenPopupStack;
                    Require(!popups.empty() && popups.back().Window, "open the bone picker for the selected track");
                    ImGuiWindow* picker = popups.back().Window;
                    io.AddInputCharactersUTF8(u8"右親指");
                    const std::string japaneseSearch = draw();
                    Require(japaneseSearch.find(u8"右拇指0") != std::string::npos && japaneseSearch.find(u8"左拇指0") == std::string::npos,
                            "search by original Japanese name and show only matching Chinese labels");
                    io.AddKeyEvent(ImGuiMod_Ctrl, true);
                    io.AddKeyEvent(ImGuiKey_A, true);
                    draw();
                    io.AddKeyEvent(ImGuiKey_A, false);
                    io.AddKeyEvent(ImGuiMod_Ctrl, false);
                    io.AddInputCharactersUTF8(u8"右拇");
                    const std::string chineseSearch = draw();
                    Require(chineseSearch.find(u8"右拇指0") != std::string::npos && chineseSearch.find(u8"左拇指0") == std::string::npos,
                            "search by Chinese name and find the same joint");
                    const ImGuiID thumb = ImHashStr("###Bone", 0, picker->GetID(u8"右親指０"));
                    ImGui::ActivateItemByID(thumb);
                    draw();
                    draw();
                    Require(selectedBone == u8"右親指０", "selecting a Chinese result highlights the original Japanese joint");
                    ImGui::SetScrollY(window, 0.f);
                    draw();
                }
            }
            selectView("Character");
            std::fprintf(stderr, "Verified %s at %u fps\n", mesh->animationClip.c_str(), grid.rate);
        }
        Require(selected != NullSceneEntity, "scene contains a skeletal mesh with an assigned animation");
        const SkeletalMeshComponent& first = *registry.TryGet<SkeletalMeshComponent>(firstTarget);
        const SkeletalMeshComponent& last = *registry.TryGet<SkeletalMeshComponent>(selected);
        const std::string previous = last.animationClip;
        const SceneEntity lastTarget = selected;
        selected = firstTarget;
        draw();
        ImGuiWindow* animationWindow = ImGui::FindWindowByName("Animation");
        const auto activateControl = [&](const char* label, bool expectSceneEdit = false) {
            ImGui::FocusWindow(animationWindow);
            ImGui::ActivateItemByID(animationWindow->GetID(label));
            draw(nullptr, 0, expectSceneEdit);
        };
        // Start with a non-looping character that does not auto-play in the scene.
        const bool assignedLoop = first.animationLoop;
        const bool assignedAutoPlay = first.animationAutoPlay;
        activateControl("Loop", true);
        Require(first.animationLoop != assignedLoop, "Loop on an assigned clip edits the character");
        if (first.animationLoop) { activateControl("Loop", true); }
        activateControl("Auto play", true);
        Require(first.animationAutoPlay != assignedAutoPlay, "Auto play on an assigned clip edits the character");
        if (first.animationAutoPlay) { activateControl("Auto play", true); }
        const bool lastLoop = last.animationLoop;
        const bool lastAutoPlay = last.animationAutoPlay;
        const fs::path firstAsset = fs::u8path(first.animationClip);
        const fs::path lastAsset = fs::u8path(previous);
        const fs::file_time_type firstWrite = fs::last_write_time(project.contentDirectory / firstAsset);
        const fs::file_time_type lastWrite = fs::last_write_time(project.contentDirectory / lastAsset);
        const fs::file_time_type sceneWrite = fs::last_write_time(scene);
        selected = lastTarget;
        draw();
        const auto openAssetPreview = [&](const fs::path& file) {
            Require(browser.OpenAsset(file), "open the animation from Content Browser");
            draw();
        };
        if (firstTarget != lastTarget)
        {
            openAssetPreview(lastAsset);
            const CompiledAnimation* initialClip = world.GetBoundAnimation(lastTarget);
            Require(initialClip && world.IsAnimationPlaying(lastTarget), "start preview on the other character");
            world.AdvanceAnimations(initialClip->Duration() * 1.25f);
            Require(world.IsAnimationPlaying(lastTarget) == lastLoop, "preview inherits each character's Loop until explicitly changed");
        }
        openAssetPreview(firstAsset);
        Require(displayed == firstTarget && last.animationClip == previous, "opening a clip selects its character without reassigning the selected entity");
        const CompiledAnimation* firstClip = world.GetBoundAnimation(firstTarget);
        Require(firstClip && world.IsAnimationPlaying(firstTarget), "opening an animation asset previews it automatically");
        const float duration = firstClip->Duration();
        world.AdvanceAnimations(duration * 1.25f);
        Require(!world.IsAnimationPlaying(firstTarget) && world.GetAnimationTime(firstTarget) == duration,
                "a fresh preview inherits its character's disabled Loop flag and stops at the last frame");
        activateControl("Loop");
        activateControl("Play");
        world.AdvanceAnimations(duration * 1.25f);
        Require(world.IsAnimationPlaying(firstTarget) && std::abs(world.GetAnimationTime(firstTarget) - duration * .25f) < .0001f,
                "turning on Loop for the preview repeats after pressing Play");
        activateControl("Loop");
        world.AdvanceAnimations(duration);
        Require(!world.IsAnimationPlaying(firstTarget) && world.GetAnimationTime(firstTarget) == duration,
                "turning off Loop in a repeating preview stops at the last frame");
        activateControl("Play");
        activateControl("Auto play");
        Require(world.IsAnimationPlaying(firstTarget), "changing Auto play preserves the current transport state");
        openAssetPreview(lastAsset);
        Require(displayed == lastTarget && !world.IsAnimationPlaying(lastTarget) && world.GetAnimationTime(lastTarget) == 0.f,
                "the next asset opens paused when preview Auto play is off");
        activateControl("Play");
        world.AdvanceAnimations(.01f);
        Require(world.IsAnimationPlaying(lastTarget) && world.GetAnimationTime(lastTarget) > 0.f,
                "play a paused asset preview manually");
        const CompiledAnimation* nextClip = world.GetBoundAnimation(lastTarget);
        Require(nextClip != nullptr, "resolve the next preview clip");
        world.AdvanceAnimations(nextClip->Duration());
        Require(!world.IsAnimationPlaying(lastTarget) && world.GetAnimationTime(lastTarget) == nextClip->Duration(),
                "the explicit non-looping preview preference carries over to another asset");
        openAssetPreview(firstAsset);
        Require(!world.IsAnimationPlaying(firstTarget) && !first.animationLoop && !first.animationAutoPlay &&
                first.animationClip == firstAsset.generic_u8string() && last.animationClip == previous &&
                last.animationLoop == lastLoop && last.animationAutoPlay == lastAutoPlay && !panel.IsDirty() &&
                fs::last_write_time(project.contentDirectory / firstAsset) == firstWrite &&
                fs::last_write_time(project.contentDirectory / lastAsset) == lastWrite && fs::last_write_time(scene) == sceneWrite,
                "asset preview controls preserve both characters' settings and leave the scene and clips untouched");
        std::fprintf(stderr, "Verified independent asset preview Loop, Auto play and manual playback\n");
        ImGui::SetWindowPos(animationWindow, {125.f, 74.f}, ImGuiCond_Always);
        ImGui::SetWindowSize(animationWindow, {745.f, 465.f}, ImGuiCond_Always);
        draw();
        draw();
        CheckPreviewResize(animationWindow, draw, previewRect, viewport);
        const ImRect floatingRect = animationWindow->Rect();
        world.SetAnimationTime(firstTarget, .25f);
        const float previewTime = world.GetAnimationTime(firstTarget);
        const std::string previewClip = panel.GetClipKey();
        ClickWindowSizeButton(animationWindow, draw);
        const ImRect workArea = static_cast<ImGuiViewportP*>(ImGui::GetMainViewport())->GetWorkRect();
        Require(previewWindow && SameWindowRect(previewWindow->Rect(), workArea),
                "maximize the floating animation editor to the viewport work area");
        ClickWindowSizeButton(previewWindow, draw);
        Require(previewWindow == animationWindow && SameWindowRect(animationWindow->Rect(), floatingRect),
                "restore the floating animation editor to its previous position and size");
        Require(displayed == firstTarget && panel.GetClipKey() == previewClip && world.GetAnimationTime(firstTarget) == previewTime &&
                !world.IsAnimationPlaying(firstTarget) && !panel.IsDirty(), "maximize and restore preserve the current animation preview");
        dockCompactPanel = true;
        draw();
        draw();
        ImGuiWindow* compact = ImGui::FindWindowByName("Animation");
        const std::string compactText = draw();
        Require(compact->DockId == compactDock && compact->Size.x == 425.f && compact->Size.y == 178.f &&
                previewWindow == compact && compactText.find("Expand workspace") != std::string::npos,
                "a 425 x 178 dock tab keeps its preview and workspace action visible");
        const ImRect dockedRect = compact->Rect();
        ClickWindowSizeButton(compact, draw);
        Require(previewWindow && previewWindow != compact && SameWindowRect(previewWindow->Rect(), workArea) && compact->DockId == compactDock,
                "maximize the docked Animation tab and preserve its dock slot");
        ClickWindowSizeButton(previewWindow, draw);
        Require(previewWindow == compact && compact->DockTabIsVisible && compact->DockId == compactDock && SameWindowRect(compact->Rect(), dockedRect),
                "restore the animation preview to its original dock");
        const RenderTarget* compactTexture = viewport.GetDisplayTexture();
        Require(compactTexture && DisplaysTexture(uiRenderer.GetSceneImage(*compactTexture)),
                "show the character image in the compact tab");
        world.SetAnimationPlaying(firstTarget, false);
        world.SetAnimationTime(firstTarget, 0.f);
        draw();
        const std::vector<uint32> compactStart = ReadPreview(*renderer.GetRenderBackend(), *compactTexture);
        world.SetAnimationTime(firstTarget, .25f);
        draw();
        Require(compactStart != ReadPreview(*renderer.GetRenderBackend(), *compactTexture), "compact tab renders live character poses");
        ImGui::ActivateItemByID(compact->GetID("Play"));
        draw();
        Require(world.IsAnimationPlaying(firstTarget), "play from compact tab");
        ImGui::ActivateItemByID(compact->GetID("Expand workspace"));
        draw();
        const std::string expandedText = draw();
        ImGuiWindow* expanded = ImGui::FindWindowByName("Animation workspace###AnimationWorkspaceWindow");
        Require(expanded && expanded == previewWindow && expanded->DockId == 0 && expandedText.find("Bone bindings") != std::string::npos &&
                compact->DockId == compactDock, "expand to a separate workspace while retaining the original dock tab");
        ImGui::FocusWindow(expanded);
        ImGui::ActivateItemByID(expanded->GetID("#CLOSE"));
        draw();
        draw();
        Require(!expanded->Active && previewWindow == compact && compact->DockTabIsVisible && compact->DockId == compactDock &&
                compact->Size.x == 425.f && compact->Size.y == 178.f, "close the workspace and return to the same character dock");
        std::fprintf(stderr, "Verified compact character dock, expansion, and return to tab\n");
        if (scene.filename() == "MotionStudy.map")
        {
            assignmentTarget = firstTarget;
            draggedClip = firstAsset.generic_u8string();
            draw();
            const auto openAssignment = [&]() {
                ImGui::ActivateItemByID(assignmentPicker);
                draw();
                draw();
                const auto& stack = ImGui::GetCurrentContext()->OpenPopupStack;
                Require(!stack.empty() && stack.back().Window && !assignmentChanged, "open the Details animation picker without editing");
                return stack.back().Window;
            };
            ImGuiWindow* picker = openAssignment();
            io.AddInputCharactersUTF8("wAvE.AnIm");
            const std::string matches = draw();
            Require(matches.find("wAvE.AnIm") != std::string::npos && matches.find("Wave.anim") != std::string::npos &&
                    !picker->DC.ChildWindows.empty() &&
                    !assignmentChanged && first.animationClip == firstAsset.generic_u8string(),
                    "search for a compatible animation without changing the assignment");
            ImGuiWindow* clips = picker->DC.ChildWindows.front();
            ImGui::ActivateItemByID(ImHashStr("Wave.anim", 0, clips->GetID("Animations/Wave.anim")));
            draw();
            Require(assignmentChanged && first.animationClip == "Animations/Wave.anim" &&
                    panel.GetClipKey() == first.animationClip && world.GetBoundAnimation(firstTarget),
                    "the Details picker replaces an active preview and binds the selected clip");
            picker = openAssignment();
            ImGui::ActivateItemByID(picker->GetID("None"));
            draw();
            Require(assignmentChanged && first.animationClip.empty() && !world.GetBoundAnimation(firstTarget),
                    "selecting None in the Details picker clears the clip");
            draw();
            io.AddMousePosEvent(clipSource.x, clipSource.y);
            draw();
            io.AddMouseButtonEvent(ImGuiMouseButton_Left, true);
            draw();
            io.AddMousePosEvent(clipDestination.x, clipDestination.y);
            draw();
            draw();
            Require(!assignmentChanged && first.animationClip.empty() && ImGui::GetDragDropPayload(),
                    "hovering over the assignment field does not bind a dragged clip");
            io.AddMouseButtonEvent(ImGuiMouseButton_Left, false);
            draw();
            Require(assignmentChanged && first.animationClip == draggedClip && world.GetBoundAnimation(firstTarget),
                    "dropping a content browser animation payload restores the original clip");
            assignmentTarget = NullSceneEntity;
            std::fprintf(stderr, "Verified Details animation search, assignment, removal and drag/drop\n");
            CheckAnimationAssignment(panel, world, document, firstTarget, lastTarget, Require);
        }
        renderer.GetRenderBackend()->FlushRenderDevices();
    }
}

void CheckAnimationPanel(const std::filesystem::path& scene, const std::filesystem::path& shaders)
{
    Require(GetBoneDisplayName(u8"右腕") == u8"右上臂" && GetBoneDisplayName(u8"右手首") == u8"右手腕",
            "distinguish the upper arm from the wrist");
    Require(GetBoneDisplayName(u8"スカート_2_10") == u8"裙摆_2_10", "preserve skirt chain and joint numbers");
    Require(GetBoneDisplayName("mixamorig:LeftArm") == "mixamorig:LeftArm", "preserve custom rig names");
    Log::Init();
    const fs::path file = fs::absolute(scene);
    const std::optional<ProjectDescriptor> project = ProjectDescriptor::FindOwner(file);
    Require(project.has_value(), "locate the scene's project");
    Require(InitializeEngine(shaders, false, 2), "initialize engine");
    Require(glfwInit() == GLFW_TRUE, "initialize GLFW");
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
    GLFWwindow* window = glfwCreateWindow(1280, 720, "Animation panel test", nullptr, nullptr);
    Require(window != nullptr, "create hidden window");
    ExercisePanel(window, *project, file);
    glfwDestroyWindow(window);
    glfwTerminate();
    ShutdownEngine();
}
