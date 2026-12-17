#include "Editor/Viewport/ViewportTools.h"
#include "Editor/Scene/ScenePanels.h"
#include "Engine/Scene/World.h"
#include <glm/ext/matrix_clip_space.hpp>
#include <glm/ext/matrix_transform.hpp>
#include <cstdlib>
#include <iostream>

using namespace MIKU;

static void CheckViewport(bool success, const char* message)
{
    if (!success)
    {
        std::cerr << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

static void CheckCameraWheel()
{
    EditorCamera camera;
    camera.FrameBounds({-1, -1, -1}, {1, 1, 1}, 800, 400);
    const EditorCamera initial = camera;
    const SceneCameraPose portrait{{0, 2, 8}, {0, 0, -1}, {0, 1, 0}, 46.f, .2f, 80.f, {}, true};
    ImGuiIO& io = ImGui::GetIO();
    const auto wheel = [&](float delta, bool acceptInput = true, const SceneCameraPose* preset = nullptr)
    {
        io.AddMouseWheelEvent(0.f, delta);
        ImGui::NewFrame();
        const bool moved = camera.NavigateViewport(acceptInput, 400, preset, {0, 2, 0});
        ImGui::EndFrame();
        return moved;
    };
    io.AddMousePosEvent(240, 180);
    wheel(0);
    io.AddMouseButtonEvent(ImGuiMouseButton_Right, true);
    wheel(0);
    CheckViewport(!wheel(.5f, false) && camera.speed == initial.speed, "Off-viewport scroll changed fly speed");
    CheckViewport(!wheel(.5f, true, &portrait) && camera.speed > initial.speed && camera.position == initial.position &&
                  camera.forward == initial.forward && camera.verticalFOV == initial.verticalFOV &&
                  camera.nearClippingPlane == initial.nearClippingPlane && camera.farClippingPlane == initial.farClippingPlane,
                  "Adjusting fly speed detached the scene camera or changed camera pose or lens");
    const float halfStep = camera.speed;
    CheckViewport(!wheel(.5f) && camera.speed > halfStep && camera.position == initial.position,
                  "Fractional wheel deltas were lost or moved the editor camera");
    const float faster = camera.speed;
    CheckViewport(!wheel(-1.f) && std::abs(camera.speed - initial.speed) < 1.e-5f,
                  "Equal and opposite wheel deltas did not restore fly speed");
    CheckViewport(!wheel(100.f) && camera.speed == EditorCamera::MaxFlySpeed &&
                  !wheel(-200.f) && camera.speed == EditorCamera::MinFlySpeed, "Wheel escaped the fly speed range");

    camera.speed = faster;
    io.AddKeyEvent(ImGuiKey_W, true);
    CheckViewport(wheel(0, true, &portrait) && std::abs(portrait.position.z - camera.position.z - faster * io.DeltaTime) < 1.e-5f,
                  "Flying from a scene camera did not use the adjusted speed");
    CheckViewport(camera.infiniteFarPlane, "Flying from a scene camera dropped the far plane mode");
    io.AddKeyEvent(ImGuiKey_W, false);
    wheel(0);
    camera.SetProjection(ViewportProjection::Front);
    const float previousHeight = camera.OrthographicHeight();
    CheckViewport(wheel(1.f) && camera.OrthographicHeight() < previousHeight && camera.speed == faster,
                  "Orthographic right-wheel no longer zooms");
    io.AddMouseButtonEvent(ImGuiMouseButton_Right, false);
    wheel(0);
    camera.SetProjection(ViewportProjection::Perspective);
    const glm::vec3 beforeDolly = camera.position;
    CheckViewport(wheel(1.f) && camera.position != beforeDolly && camera.speed == faster,
                  "Ordinary perspective wheel no longer dollies");
}

static void CheckGizmoInput()
{
    ImGuiContext* previous = ImGui::GetCurrentContext();
    ImGuiContext* context = ImGui::CreateContext();
    ImGui::SetCurrentContext(context);
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.DisplaySize = {800, 600};
    unsigned char* pixels = nullptr;
    int width = 0, height = 0;
    io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height);
    World world("Gizmo input");
    EntityRegistry& registry = world.GetEntityRegistry();
    const SceneEntity a = registry.CreateEntity("Parent"), b = registry.CreateEntity("Second"),
                      child = registry.CreateEntity("Child");
    registry.SetParent(child, a);
    registry.Add<StaticMeshComponent>(a);
    SkeletalMeshComponent& rig = registry.Add<SkeletalMeshComponent>(b);
    rig.boneRotations["Wrist"] = {0, 18, 0};
    registry.TryGet<TransformComponent>(a)->position.x = -1;
    registry.TryGet<TransformComponent>(b)->position.x = 1;
    registry.TryGet<TransformComponent>(child)->position.y = 1;
    ScenePanels panels;
    panels.SetSelection({a, child, b});
    ViewportTools tools;
    const glm::mat4 view = glm::lookAtRH(glm::vec3(0, 0, 5), glm::vec3(0), glm::vec3(0, 1, 0));
    const glm::mat4 projection = glm::perspectiveRH_ZO(glm::radians(55.0f), 1.0f, 0.1f, 100.0f);
    tools.SetView(view, projection, {50, 50}, {400, 400});
    int overlayVertices = 0;
    const auto frame = [&]
    {
        ImGui::NewFrame();
        ViewportTools::BeginFrame();
        ImGui::SetNextWindowPos({0, 0});
        ImGui::SetNextWindowSize({700, 550});
        ImGui::Begin("Test viewport", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove);
        const int verticesBefore = ImGui::GetWindowDrawList()->VtxBuffer.Size;
        const bool changed = tools.Interact(world, panels, true);
        overlayVertices = ImGui::GetWindowDrawList()->VtxBuffer.Size - verticesBefore;
        ImGui::End();
        ImGui::Render();
        return changed;
    };
    io.AddMousePosEvent(250, 250);
    frame();
    frame();
    io.AddMouseButtonEvent(0, true);
    frame();
    CheckViewport(tools.IsEditing(), "Clicking the translation handle did not begin a drag");
    io.AddMousePosEvent(280, 250);
    CheckViewport(frame(), "A pointer move on the translation handle did not edit transforms");
    io.AddMouseButtonEvent(0, false);
    frame();
    const glm::vec3 afterA = registry.TryGet<TransformComponent>(a)->position,
                    afterB = registry.TryGet<TransformComponent>(b)->position;
    CheckViewport(!tools.IsEditing() && afterA.x > -0.9f && std::abs((afterB.x - afterA.x) - 2.0f) < 1e-4f &&
                      registry.TryGet<TransformComponent>(child)->position == glm::vec3(0, 1, 0) &&
                      rig.boneRotations.at("Wrist") == glm::vec3(0, 18, 0),
                  "Group translation lost spacing or applied the delta to an already moved child twice");

    io.AddKeyEvent(ImGuiKey_R, true);
    io.AddMousePosEvent(280, 250);
    frame();
    io.AddKeyEvent(ImGuiKey_R, false);
    io.AddMouseButtonEvent(0, true);
    frame();
    CheckViewport(tools.IsEditing(), "R did not activate a scale handle");
    io.AddMousePosEvent(304, 250);
    CheckViewport(frame(), "Dragging the scale handle produced no edit");
    io.AddMouseButtonEvent(0, false);
    frame();
    CheckViewport(registry.TryGet<TransformComponent>(a)->scale.x != 1.0f &&
                      registry.TryGet<TransformComponent>(a)->scale == registry.TryGet<TransformComponent>(b)->scale,
                  "Scale was not applied consistently to the group");
    const auto project = [&](glm::vec3 position)
    {
        const glm::vec4 point = projection * view * glm::vec4(position, 1);
        return ImVec2(250 + 200 * point.x / point.w, 250 - 200 * point.y / point.w);
    };
    const ImVec2 pivot = project(
        (registry.TryGet<TransformComponent>(a)->position + registry.TryGet<TransformComponent>(b)->position) * 0.5f);
    io.AddKeyEvent(ImGuiKey_E, true);
    io.AddMousePosEvent(pivot.x + 17, pivot.y - 17);
    frame();
    io.AddKeyEvent(ImGuiKey_E, false);
    io.AddMouseButtonEvent(0, true);
    frame();
    CheckViewport(tools.IsEditing(), "E did not activate the rotation ring");
    io.AddMousePosEvent(pivot.x + 17, pivot.y + 17);
    CheckViewport(frame(), "Rotation ring drag did not update the group");
    io.AddMouseButtonEvent(0, false);
    frame();
    CheckViewport(glm::length(registry.TryGet<TransformComponent>(a)->rotationDegrees) > 15 &&
                      registry.TryGet<TransformComponent>(child)->rotationDegrees == glm::vec3(0),
                  "Group rotation was lost or applied twice to a selected child");

    // Include both roots and the child in a projected marquee.
    panels.SelectEntity(NullSceneEntity);
    io.AddMousePosEvent(80, 80);
    frame();
    io.AddMouseButtonEvent(0, true);
    frame();
    io.AddMousePosEvent(440, 430);
    frame();
    io.AddMouseButtonEvent(0, false);
    frame();
    CheckViewport(panels.GetSelection().size() == 3, "Viewport marquee failed to select the projected entities");
    panels.SelectEntity(NullSceneEntity);
    registry.Remove<SkeletalMeshComponent>(b);
    registry.Add<CameraComponent>(b);
    const ImVec2 cameraIcon = project(glm::vec3(registry.GetWorldTransform(b)[3]));
    io.AddMousePosEvent(cameraIcon.x, cameraIcon.y);
    frame();
    io.AddMouseButtonEvent(0, true);
    frame();
    io.AddMouseButtonEvent(0, false);
    frame();
    CheckViewport(panels.GetSelectedEntity() == b, "Clicking a camera icon did not select its entity");
    frame();
    CheckViewport(overlayVertices > 0, "Editing view did not draw the camera overlay");
    tools.gameView = true;
    io.AddMouseButtonEvent(0, true);
    CheckViewport(!frame() && !tools.IsEditing() && overlayVertices == 0, "Game View drew or activated an editing overlay");
    io.AddMouseButtonEvent(0, false);
    frame();
    tools.gameView = false;
    frame();
    CheckViewport(panels.GetSelectedEntity() == b && overlayVertices > 0, "Leaving Game View lost the selection or its overlays");
    CheckCameraWheel();
    ImGui::DestroyContext(context);
    ImGui::SetCurrentContext(previous);
}

void CheckViewportTools()
{
    CheckGizmoInput();
    ViewportTools tools;
    const glm::mat4 view = glm::lookAtRH(glm::vec3(0, 0, 5), glm::vec3(0), glm::vec3(0, 1, 0));
    const glm::mat4 projection = glm::perspectiveRH_ZO(glm::radians(60.0f), 2.0f, 0.1f, 100.0f);
    const ImVec2 imageMin(112, 74), imageSize(400, 200), center(312, 174);
    tools.SetView(view, projection, imageMin, imageSize);
    glm::vec3 origin, direction;
    float length;
    CheckViewport(tools.Ray(center, origin, direction, length) && glm::length(direction - glm::vec3(0, 0, -1)) < 1e-5f &&
                      std::abs(origin.z - 4.9f) < 1e-5f,
                  "Viewport picking did not use the actual image rectangle and DirectX near plane");
    CheckViewport(!tools.Ray({100, 74}, origin, direction, length), "Picking included a letterbox margin");
    tools.SetView(view, projection, {224, 148}, {800, 400});
    CheckViewport(tools.Ray({624, 348}, origin, direction, length) && std::abs(direction.x) < 1e-5f &&
                      std::abs(direction.y) < 1e-5f,
                  "DPI scaling changed the center pick ray");
    const glm::mat4 ortho = glm::orthoRH_ZO(-2.0f, 2.0f, -1.0f, 1.0f, 0.1f, 100.0f);
    tools.SetView(view, ortho, imageMin, imageSize);
    CheckViewport(tools.Ray({412, 174}, origin, direction, length) && std::abs(origin.x - 1.0f) < 1e-5f &&
                      std::abs(direction.x) < 1e-5f,
                  "Orthographic picking requires translated parallel rays");
    World empty("Placement test");
    const glm::mat4 top = glm::lookAtRH(glm::vec3(0, 5, 0), glm::vec3(0), glm::vec3(0, 0, -1));
    tools.SetView(top, ortho, imageMin, imageSize);
    CheckViewport(glm::length(tools.Placement(empty, {412, 174}, {}) - glm::vec3(1, 0, 0)) < 1e-5f,
                  "A dropped asset missed the ground under the cursor");
    EditorCamera camera;
    CheckViewport(camera.FrameBounds({-1, -1, -1}, {1, 1, 1}, 800, 400), "Could not frame viewport");
    camera.SetProjection(ViewportProjection::Top);
    CheckViewport(camera.OrthographicHeight() > 0.0f && camera.forward == glm::vec3(0, -1, 0),
                  "Top orthographic camera orientation is wrong");
    camera.SetProjection(ViewportProjection::Perspective);
    CheckViewport(camera.OrthographicHeight() == 0.0f, "Perspective camera retained its orthographic extent");
}
