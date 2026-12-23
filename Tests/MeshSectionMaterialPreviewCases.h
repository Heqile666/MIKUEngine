#pragma once

static void CheckMeshSectionMaterialPreview(MikuEngine& engine, Renderer& renderer, const std::filesystem::path& output)
{
    const auto root = std::filesystem::absolute(output / "SectionMaterial" / "Content");
    std::filesystem::create_directories(root);
    std::ofstream(root / "Section.hlsl") << R"hlsl(
        // @domain Surface
        // @vertexModifier ModifySurfaceVertex
        float Strength = 0; // @primitiveData
        float InstanceGain = 0; // @instanceData
        float Weight = 0; // @vertexAttribute("Weight")
        float Gain = 0;
        Texture2D PreviewMap;
        void ModifySurfaceVertex(inout VertexOutput v) { v.color.r = Strength * InstanceGain; }
        float4 PSMain(VertexOutput v) : SV_Target {
            return float4(v.color.r * draw.baseColorFactor.r, PreviewMap.Sample(linearWrap, v.uv).g * Gain,
                          v.Weight * GetViewUniforms().worldTimeSeconds, 1);
        }
    )hlsl";
    std::ofstream(root / "Section.mat") << R"({
        "version":1,"shader":"Section.hlsl",
        "renderState":{"depthPrepass":false,"depthCompare":"equal","depthWrite":true,
                       "stencil":{"reference":8,"compare":"equal"}},
        "parameters":{"PreviewMap":"Base.png"}
    })";
    const uint8 base[] = {255, 0, 0, 255}, overridden[] = {0, 128, 0, 255};
    Check(stbi_write_png((root / "Base.png").string().c_str(), 1, 1, 4, base, 4) &&
          stbi_write_png((root / "Override.png").string().c_str(), 1, 1, 4, overridden, 4),
          "Cannot write section preview textures");

    World world("Section material preview", renderer.GetResources());
    auto& assets = world.GetAssetManager();
    Check(assets.RegisterMaterial(root, "Section.mat") && assets.RegisterShaderTexture(root, "Override.png"),
          "Cannot register section preview material and override texture");
    SceneAsset model{};
    model.vertices = {{{-1, -1, 0}, {0, 0, 1}, {}}, {{1, -1, 0}, {0, 0, 1}, {}}, {{0, 1, 0}, {0, 0, 1}, {}}};
    model.sections = {{0, 3, 0, "Other"}, {0, 3, 1, "Selected", {{"Weight", {1, {.8f, .8f, .8f}}}}}};
    model.slots = {{"Other", {}}, {"Selected", {}}};
    Check(assets.RegisterMeshAsset("Section.gltf", model), "Cannot register section preview geometry");
    auto& registry = world.GetEntityRegistry();
    auto& mesh = registry.Add<StaticMeshComponent>(registry.CreateEntity("Scene mesh"));
    mesh.SetModel("Section.gltf");
    Check(mesh.SetSlotMaterial("Selected", "Section.mat"), "Cannot override the selected slot material");
    auto& slot = mesh.slotOverrides.at("Selected");
    slot.tint.r = .5f;
    slot.shaderParameters["Gain"] = {ShaderParameterType::Float, {.5f}, {}};
    slot.shaderParameters["PreviewMap"] = {ShaderParameterType::Texture2D, {}, "Override.png"};
    mesh.primitiveData["Strength"] = {ShaderParameterType::Float, {.8f}, {}};
    mesh.instances.resize(1);
    mesh.instances.front().customData["InstanceGain"] = {ShaderParameterType::Float, {.5f}, {}};
    world.Tick(.25f);
    const auto& scene = world.SyncScene();
    Check(scene.GetPrimitives().size() == 1 && scene.GetPrimitives().front()->meshBatches.size() == 2,
          "Cannot publish the two-section preview fixture");
    const auto& source = *scene.GetPrimitives().front();
    const auto& batch = source.meshBatches[1];
    Check(batch.surface->renderState.depthStencil &&
          batch.surface->renderState.depthStencil->stencilTestEnable &&
          batch.surface->renderState.depthStencil->depthCompareFunction == SurfaceCompareOp::Equal,
          "The preview test did not author scene-dependent depth and stencil");
    PreviewScene preview;
    glm::vec3 center;
    float radius;
    Check(preview.SetMeshBatch(source, 1, center, radius, SceneViewMode::Lit, &scene.GetEnvironment()),
          "Cannot isolate the selected material section");

    constexpr uint32 size = 64;
    RenderTarget target;
    Check(engine.BeginFrame() && renderer.ResizeSceneTarget(target, size, size, "SectionMaterialPreview"),
          "Cannot allocate the section preview target");
    SceneViewDescription desc;
    desc.SetRenderTarget(target);
    desc.cameraPosition = center + glm::vec3(0, 0, 3);
    desc.orthographicHeight = 2.5f;
    desc.environment = SceneViewEnvironment::Studio;
    desc.worldTimeSeconds = world.GetWorldTimeSeconds();
    auto family = preview.BuildView(desc);
    const auto& shown = family.GetViews().front().GetScene()->GetPrimitives();
    Check(shown.size() == 1 && shown.front()->meshBatches.size() == 1 &&
          shown.front()->meshBatches.front().surface->parameters.shader == batch.surface->parameters.shader &&
          batch.surface->renderState.depthStencil->stencilCompare == SurfaceCompareOp::Equal,
          "The preview changed the source binding or did not isolate the selected section");
    Check(renderer.RenderViewFamily(family), "Cannot render the section's effective material");
    void* data = nullptr;
    renderer.GetRenderBackend()->GetTextureReadbackData(target.GetHandle(), &data, RenderBackendResourceState::ShaderResource);
    Check(data != nullptr, "Cannot read the section material preview");
    const auto* pixel = static_cast<const uint8*>(data) + (size / 2 * size + size / 2) * 4;
    Check(std::abs(pixel[0] - 51) <= 2 && std::abs(pixel[1] - 64) <= 2 && std::abs(pixel[2] - 51) <= 2,
          "Isolated pixels lost texture/scalar overrides, tint, or the vertex, primitive, instance or time inputs");
    Check(engine.EndFrame(), "Cannot fence the section material preview");
}
