#include "Editor/Viewport/ViewportTools.h"
#include "Editor/Scene/ScenePanels.h"
#include "Engine/World/World.h"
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

static void CheckCameraNavigation()
{
    EditorCamera camera;
    camera.FrameBounds({-1, -1, -1}, {1, 1, 1}, 400, 400);
    const EditorCamera initial = camera;
    ImGuiIO& io = ImGui::GetIO();
    const auto frame = [&](bool enabled = true)
    {
        ImGui::NewFrame();
        const bool moved = camera.NavigateViewport(enabled, 400, nullptr, {}, {80, 40});
        ImGui::EndFrame();
        return moved;
    };
    const auto drag = [&](ImGuiMouseButton button, bool alt = false, bool both = false)
    {
        io.AddMousePosEvent(200, 200);
        io.AddKeyEvent(ImGuiMod_Alt, alt);
        io.AddMouseButtonEvent(button, true);
        if (both) { io.AddMouseButtonEvent(ImGuiMouseButton_Left, true); }
        frame();
        io.AddMousePosEvent(240, 180);
        CheckViewport(frame(), "Viewport drag did not move the camera");
        io.AddMouseButtonEvent(button, false);
        if (both) { io.AddMouseButtonEvent(ImGuiMouseButton_Left, false); }
        io.AddKeyEvent(ImGuiMod_Alt, false);
        frame();
    };
    drag(ImGuiMouseButton_Right);
    CheckViewport(camera.position == initial.position && camera.forward.x > 0.f && camera.forward.y > 0.f,
                  "RMB should look around in place, not orbit the selection");
    const glm::vec3 facing = camera.forward;
    camera.FrameBounds({1, 0, -1}, {3, 2, 1}, 800, 400);
    CheckViewport(glm::length(facing - camera.forward) < 1.e-5f &&
                  glm::length(glm::normalize(glm::vec3(2, 1, 0) - camera.position) - facing) < 1.e-5f,
                  "Focusing the selection reset the viewing angle");
    const glm::vec3 focused = camera.position;
    camera.SetProjection(ViewportProjection::Top);
    camera.SetProjection(ViewportProjection::Left);
    camera.SetProjection(ViewportProjection::Perspective);
    CheckViewport(glm::length(camera.position - focused) < 1.e-5f && glm::length(camera.forward - facing) < 1.e-5f,
                  "Leaving an orthographic view lost the original perspective");
    camera = initial;
    drag(ImGuiMouseButton_Left);
    CheckViewport(camera.position.z < initial.position.z && camera.forward.x > 0.f &&
                  camera.position.y == initial.position.y && camera.forward.y == 0.f,
                  "LMB drag should walk on the ground and yaw");
    camera = initial;
    drag(ImGuiMouseButton_Left, true);
    CheckViewport(camera.position != initial.position &&
                  glm::length(camera.position + camera.forward * glm::length(initial.position)) < 1.e-4f,
                  "Alt + LMB did not orbit the framed point");
    camera = initial;
    drag(ImGuiMouseButton_Right, true);
    CheckViewport(camera.position.z < initial.position.z && camera.forward == initial.forward,
                  "Alt + RMB did not dolly toward the focus");
    camera = initial;
    drag(ImGuiMouseButton_Middle);
    CheckViewport(camera.position.x > 0.f && camera.position.y > 0.f && camera.forward == initial.forward,
                  "MMB did not pan in the screen plane");
    camera = initial;
    drag(ImGuiMouseButton_Middle, true);
    CheckViewport(camera.position.x > 0.f && camera.position.y > 0.f && camera.forward == initial.forward,
                  "Alt + MMB did not pan relative to the focus");
    camera = initial;
    drag(ImGuiMouseButton_Right, false, true);
    CheckViewport(camera.position.x > 0.f && camera.position.y > 0.f && camera.forward == initial.forward,
                  "LMB + RMB did not pan");

    camera = initial;
    camera.SetProjection(ViewportProjection::Front);
    const auto pointAtCursor = [&] { return camera.position + glm::vec3(.2f, -.1f, 0) * camera.OrthographicHeight(); };
    const glm::vec3 anchor = pointAtCursor();
    io.AddMouseWheelEvent(0.f, 1.f);
    CheckViewport(frame() && glm::length(pointAtCursor() - anchor) < 1.e-5f, "Orthographic scroll lost the cursor anchor");
    const float beforeZoom = camera.OrthographicHeight();
    drag(ImGuiMouseButton_Right, false, true);
    CheckViewport(camera.OrthographicHeight() < beforeZoom, "LMB + RMB did not zoom an orthographic viewport");
    const glm::vec3 beforePan = camera.position;
    drag(ImGuiMouseButton_Right);
    CheckViewport(camera.position != beforePan && camera.forward == initial.forward, "RMB rotated an orthographic view");

    camera = initial;
    io.AddMouseButtonEvent(ImGuiMouseButton_Right, true);
    io.AddKeyEvent(ImGuiKey_UpArrow, true);
    io.AddKeyEvent(ImGuiKey_Keypad6, true);
    io.AddKeyEvent(ImGuiKey_Keypad9, true);
    CheckViewport(frame() && camera.position.z < initial.position.z && camera.position.x > 0.f && camera.position.y > 0.f,
                  "Flying did not accept arrow and numeric keypad aliases");
    io.AddKeyEvent(ImGuiKey_UpArrow, false);
    io.AddKeyEvent(ImGuiKey_Keypad6, false);
    io.AddKeyEvent(ImGuiKey_Keypad9, false);
    io.AddKeyEvent(ImGuiKey_Z, true);
    CheckViewport(frame() && camera.verticalFOV > initial.verticalFOV, "RMB + Z did not widen the lens");
    io.AddKeyEvent(ImGuiKey_Z, false);
    io.AddKeyEvent(ImGuiKey_Keypad3, true);
    frame();
    CheckViewport(frame() && camera.verticalFOV < initial.verticalFOV, "RMB + Numpad 3 did not narrow the lens");
    io.AddKeyEvent(ImGuiKey_Keypad3, false);
    frame(false);
    CheckViewport(camera.verticalFOV == initial.verticalFOV, "Losing focus did not restore field of view");
    io.AddMousePosEvent(270, 150);
    frame();
    const glm::vec3 beforeLift = camera.position;
    io.AddKeyEvent(ImGuiKey_R, true);
    CheckViewport(frame() && camera.position.y > beforeLift.y &&
                  std::abs(glm::dot(camera.position - beforeLift, camera.forward)) < 1.e-5f, "RMB + R did not lift locally");
    io.AddKeyEvent(ImGuiKey_R, false);
    io.AddKeyEvent(ImGuiKey_F, true);
    CheckViewport(frame() && glm::length(camera.position - beforeLift) < 1.e-5f, "RMB + F did not lower locally");
    io.AddKeyEvent(ImGuiKey_F, false);
    io.AddMouseButtonEvent(ImGuiMouseButton_Right, false);
    frame();
}

static void CheckViewportCapture()
{
    ViewportTools tools;
    ImGuiIO& io = ImGui::GetIO();
    const auto frame = [&](bool overImage, bool blocked = false) {
        ImGui::NewFrame();
        ImGui::Begin("Capture");
        const auto input = tools.RoutePointer(overImage, blocked, true);
        ImGui::End();
        ImGui::EndFrame();
        return input;
    };
    io.AddMousePosEvent(180, 120);
    frame(true);
    io.AddMouseButtonEvent(ImGuiMouseButton_Right, true);
    CheckViewport(frame(true).camera, "A right press over the image did not claim the camera");
    io.AddMousePosEvent(730, 520);
    const auto outside = frame(false);
    CheckViewport(outside.camera && !outside.tools, "Leaving the image ended a camera drag");
    CheckViewport(!frame(false, true).camera && !frame(true).camera,
                  "An interrupted drag resumed without a new mouse press");
    io.AddMouseButtonEvent(ImGuiMouseButton_Right, false);
    frame(false);
    io.AddMouseButtonEvent(ImGuiMouseButton_Left, true);
    frame(false);
    io.AddMousePosEvent(160, 120);
    io.AddMouseButtonEvent(ImGuiMouseButton_Right, true);
    const auto external = frame(true);
    CheckViewport(!external.camera && !external.tools, "Dragging from a different panel captured the scene viewport");
    io.AddMouseButtonEvent(ImGuiMouseButton_Right, false);
    io.AddMouseButtonEvent(ImGuiMouseButton_Left, false);
    frame(true);
    io.AddMouseButtonEvent(ImGuiMouseButton_Middle, true);
    CheckViewport(frame(true).camera, "Releasing all buttons did not reset capture");
    tools.ResetForScene();
    CheckViewport(!frame(true).camera, "Switching maps leaked a drag into the next map");
    io.AddMouseButtonEvent(ImGuiMouseButton_Middle, false);
    frame(true);
}

static void CheckGizmoAxisDirections()
{
    World world("Gizmo axes");
    ScenePanels panels;
    panels.SelectEntity(world.GetEntityRegistry().CreateEntity("Pivot"));
    ViewportTools tools;
    const auto projection = glm::perspectiveRH_ZO(glm::radians(55.f), 1.f, .1f, 100.f);
    ImGui::GetIO().AddMousePosEvent(70.f, 70.f);
    for (unsigned octant = 0; octant < 8; ++octant)
    {
        const glm::vec3 eye(octant & 1 ? 3.f : -3.f, octant & 2 ? 3.f : -3.f, octant & 4 ? 3.f : -3.f);
        const auto view = glm::lookAtRH(eye, glm::vec3(0), glm::vec3(0, 1, 0));
        tools.SetView(view, projection, {50, 50}, {400, 400});
        ImGui::NewFrame();
        ViewportTools::BeginFrame();
        ImGui::SetNextWindowPos({0, 0});
        ImGui::SetNextWindowSize({700, 550});
        ImGui::Begin("Axis projection", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove);
        const auto& draw = *ImGui::GetWindowDrawList();
        const int handles = draw.IdxBuffer.Size;
        tools.Interact(world, panels, true);
        const int compass = draw.IdxBuffer.Size;
        DrawViewportAxes({400, 100}, glm::mat3(view));

        // Measure the largest solid triangle of each color. The move-plane outlines use the same
        // colors as the arrows and their thin corners can extend farther than the arrowheads.
        const auto direction = [&](int begin, int end, glm::vec2 origin, int axis) {
            glm::vec2 tip(0);
            float largest = 0.f;
            for (int i = begin; i < end; i += 3)
            {
                const auto& a = draw.VtxBuffer[draw.IdxBuffer[i]];
                const auto& b = draw.VtxBuffer[draw.IdxBuffer[i + 1]];
                const auto& c = draw.VtxBuffer[draw.IdxBuffer[i + 2]];
                if (a.col != b.col || b.col != c.col) { continue; }
                const auto color = ImGui::ColorConvertU32ToFloat4(a.col);
                const float rgb[] = {color.x, color.y, color.z};
                if (color.w < .99f || rgb[axis] < .5f || rgb[axis] <= rgb[(axis + 1) % 3] || rgb[axis] <= rgb[(axis + 2) % 3])
                { continue; }
                const glm::vec2 p(a.pos.x, a.pos.y), q(b.pos.x, b.pos.y), r(c.pos.x, c.pos.y);
                const float area = std::abs((q.x-p.x)*(r.y-p.y) - (q.y-p.y)*(r.x-p.x));
                if (area > largest) { largest = area; tip = (p + q + r) / 3.f - origin; }
            }
            CheckViewport(glm::length(tip) > 8.f, "Missing X, Y or Z axis in the viewport overlay");
            return glm::normalize(tip);
        };
        for (int axis = 0; axis < 3; ++axis)
        {
            glm::vec4 endpoint(0, 0, 0, 1);
            endpoint[axis] = 1.f;
            const auto clip = projection * view * endpoint;
            const auto positive = glm::normalize(glm::vec2(clip.x, -clip.y));
            CheckViewport(glm::dot(positive, direction(handles, compass, {250, 250}, axis)) > .95f,
                          "Orbiting flipped a translation arrow away from its positive world axis");
            CheckViewport(glm::dot(positive, direction(compass, draw.IdxBuffer.Size, {400, 100}, axis)) > .95f,
                          "The viewport orientation marker disagrees with the positive world axis");
        }
        ImGui::End();
        ImGui::Render();
    }
}

static void CheckGizmoInput()
{
    ImGuiContext* previous = ImGui::GetCurrentContext();
    ImGuiContext* context = ImGui::CreateContext();
    ImGui::SetCurrentContext(context);
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.ConfigInputTrickleEventQueue = false;
    io.DisplaySize = {800, 600};
    unsigned char* pixels = nullptr;
    int width = 0, height = 0;
    io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height);
    CheckGizmoAxisDirections();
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
    EditorCamera camera;
    bool navigating = false;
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
        tools.HandleShortcuts(camera, panels, registry, {});
        navigating = tools.WantsNavigation(camera.projection == ViewportProjection::Perspective);
        const int verticesBefore = ImGui::GetWindowDrawList()->VtxBuffer.Size;
        const bool changed = tools.Interact(world, panels, !navigating);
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

    // A plain perspective drag navigates, even if the cursor returns to the initial position.
    io.AddMousePosEvent(80, 80);
    frame();
    io.AddMouseButtonEvent(0, true);
    frame();
    io.AddMousePosEvent(440, 430);
    frame();
    CheckViewport(navigating && !tools.IsEditing(), "Perspective drag did not reserve the camera");
    io.AddMousePosEvent(80, 80);
    frame();
    io.AddMouseButtonEvent(0, false);
    frame();
    CheckViewport(panels.GetSelection().size() == 3, "Left drag cleared the selection on release");

    // Ctrl + Alt marquee includes both roots and the child in perspective.
    panels.SelectEntity(NullSceneEntity);
    io.AddKeyEvent(ImGuiMod_Ctrl, true);
    io.AddKeyEvent(ImGuiMod_Alt, true);
    io.AddMousePosEvent(80, 80);
    frame();
    io.AddMouseButtonEvent(0, true);
    frame();
    io.AddMousePosEvent(440, 430);
    frame();
    io.AddMouseButtonEvent(0, false);
    frame();
    CheckViewport(panels.GetSelection().size() == 3, "Viewport marquee failed to select the projected entities");
    io.AddKeyEvent(ImGuiMod_Ctrl, false);
    io.AddKeyEvent(ImGuiMod_Alt, false);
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
    const auto shortcut = [&](ImGuiKey key, bool ctrl = false, bool alt = false, bool shift = false)
    {
        io.AddKeyEvent(ImGuiMod_Ctrl, ctrl);
        io.AddKeyEvent(ImGuiMod_Alt, alt);
        io.AddKeyEvent(ImGuiMod_Shift, shift);
        io.AddKeyEvent(key, true);
        frame();
        io.AddKeyEvent(key, false);
        io.AddKeyEvent(ImGuiMod_Ctrl, false);
        io.AddKeyEvent(ImGuiMod_Alt, false);
        io.AddKeyEvent(ImGuiMod_Shift, false);
        frame();
    };
    shortcut(ImGuiKey_Q);
    io.AddMouseButtonEvent(0, true);
    frame();
    CheckViewport(!tools.IsEditing(), "Q left the transform handle enabled");
    io.AddMouseButtonEvent(0, false);
    frame();
    shortcut(ImGuiKey_Space);
    const glm::vec3 originalPosition = registry.TryGet<TransformComponent>(b)->position;
    io.AddMouseButtonEvent(ImGuiMouseButton_Middle, true);
    frame();
    io.AddMousePosEvent(cameraIcon.x + 30, cameraIcon.y);
    frame();
    CheckViewport(!navigating && registry.TryGet<TransformComponent>(b)->position == originalPosition,
                  "MMB drag on the pivot moved the entity or camera");
    io.AddMouseButtonEvent(ImGuiMouseButton_Middle, false);
    frame();
    io.AddMouseButtonEvent(ImGuiMouseButton_Left, true);
    frame();
    CheckViewport(tools.IsEditing(), "Space did not enable the move handle at the updated pivot");
    tools.CancelInteraction();
    io.AddMouseButtonEvent(ImGuiMouseButton_Left, false);
    frame();
    CheckViewport(!tools.IsEditing(), "Cancelling a drag left the transform handle active");

    shortcut(ImGuiKey_J, false, true, true);
    CheckViewport(camera.projection == ViewportProjection::Bottom && camera.forward.y > 0.f,
                  "Alt + Shift + J missed the bottom orthographic projection");
    shortcut(ImGuiKey_9, true);
    shortcut(ImGuiKey_G, false, true);
    camera.speed = 7.f;
    shortcut(ImGuiKey_9);
    CheckViewport(camera.projection == ViewportProjection::Bottom && camera.speed == 7.f,
                  "Bookmark 9 was not restored or reset the user's speed");
    tools.ResetForScene();
    shortcut(ImGuiKey_G, false, true);
    shortcut(ImGuiKey_9);
    CheckViewport(camera.projection == ViewportProjection::Perspective, "A bookmark survived switching maps");
    shortcut(ImGuiKey_2, false, true);
    CheckViewport(tools.viewMode == SceneViewMode::Wireframe, "Alt + 2 failed to switch to wireframe");
    shortcut(ImGuiKey_R, true);
    shortcut(ImGuiKey_F11);
    CheckViewport(!tools.realtime && tools.immersive, "Ctrl + R and F11 did not toggle realtime and immersive mode");
    shortcut(ImGuiKey_R, true);
    shortcut(ImGuiKey_F11);
    CheckViewport(tools.realtime && !tools.immersive, "Viewport mode shortcuts did not restore their defaults");
    const auto box = [&](ImGuiMouseButton button, bool shift, bool ctrl)
    {
        io.AddKeyEvent(ImGuiMod_Shift, shift);
        io.AddKeyEvent(ImGuiMod_Ctrl, ctrl);
        io.AddMousePosEvent(55, 55);
        frame();
        io.AddMouseButtonEvent(button, true);
        frame();
        io.AddMousePosEvent(445, 445);
        frame();
        CheckViewport(!navigating, "Marquee selection was consumed by navigation");
        io.AddMouseButtonEvent(button, false);
        frame();
        io.AddKeyEvent(ImGuiMod_Shift, false);
        io.AddKeyEvent(ImGuiMod_Ctrl, false);
        frame();
    };
    const SceneEntity outside = registry.CreateEntity("Outside marquee");
    registry.TryGet<TransformComponent>(outside)->position.x = 8.f;
    panels.SelectEntity(outside);
    box(ImGuiMouseButton_Left, true, false);
    CheckViewport(panels.GetSelection().size() == 4, "Shift + left drag in perspective moved the camera or lost the selection");
    shortcut(ImGuiKey_H, false, true);
    tools.SetView(view, glm::orthoRH_ZO(-4.f, 4.f, -4.f, 4.f, .1f, 100.f), {50, 50}, {400, 400});
    panels.SelectEntity(outside);
    box(ImGuiMouseButton_Left, true, false);
    CheckViewport(panels.GetSelection().size() == 4, "Shift marquee did not extend the selection");
    box(ImGuiMouseButton_Right, false, true);
    CheckViewport(panels.GetSelection().size() == 1 && panels.GetSelectedEntity() == outside,
                  "Ctrl + RMB marquee did not subtract exclusively inside the box");
    box(ImGuiMouseButton_Left, false, false);
    CheckViewport(panels.GetSelection().size() == 3, "Plain orthographic marquee did not replace the selection");
    CheckCameraWheel();
    CheckCameraNavigation();
    CheckViewportCapture();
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
    glm::mat4 infinite = projection;
    infinite[2][2] = -1.f;
    infinite[3][2] = -.1f;
    tools.SetView(view, infinite, imageMin, imageSize);
    CheckViewport(tools.Ray(center, origin, direction, length) && std::abs(origin.z - 4.9f) < 1e-5f &&
                  glm::length(direction - glm::vec3(0, 0, -1)) < 1e-5f && length > 10000.f,
                  "An infinite far plane invalidated the viewport pick ray");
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
