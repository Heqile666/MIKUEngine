#include "Engine/Animation/AnimationClip.h"
#include "Engine/Animation/AnimationFrameGrid.h"
#include "Engine/Animation/MeshSkinning.h"
#include "Foundation/Hash/Sha256.h"
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>
#include <fstream>
#include <future>
#include <iostream>

// The draw vertices can belong to a helper branch even when only the control branch is keyed.
static bool CheckHelperSkinning()
{
    using namespace MIKU;
    const glm::mat4 alongX = glm::translate(glm::mat4(1.f), glm::vec3(1.f, 0.f, 0.f));
    const glm::mat4 origin(1.f);
    SceneAsset asset;
    asset.skeleton.emplace();
    asset.skeleton->bones = {{"Control", -1, origin, origin}, {"Goal", 0, alongX, glm::inverse(alongX)},
                             {"Helper", -1, origin, origin}, {"Tip", 2, alongX, glm::inverse(alongX)}};
    asset.skeleton->singleLinkIK = {{2, 3, 1}};
    SceneVertex vertex{};
    vertex.position = {1.f, 0.f, 0.f};
    vertex.normal = {0.f, 0.f, 1.f};
    asset.vertices = {vertex};
    asset.skinWeights = {{{2, 0, 0, 0}, {1.f, 0.f, 0.f, 0.f}}};
    MeshSkinning skin;
    if (!skin.Initialize(asset, nullptr)) { return false; }
    std::vector<BonePose> local(4);
    local[0].rotation = glm::angleAxis(glm::radians(90.f), glm::vec3(0, 0, 1));
    const std::vector<BonePose> solved = skin.ComposePose(local, {});
    const std::vector<BonePose> baked = skin.ComposePose(local, {}, true);
    std::vector<SceneVertex> vertices;
    std::vector<MeshSkinning::Bounds> bounds;
    std::vector<std::uint32_t> changed;
    skin.UpdateLocalPose({}, solved, vertices, bounds, changed);
    if (vertices.size() != 1 || glm::length(vertices[0].position - glm::vec3(0, 1, 0)) > 1e-5f) { return false; }
    skin.UpdateLocalPose(solved, baked, vertices, bounds, changed);
    if (glm::length(vertices[0].position - vertex.position) > 1e-5f) { return false; }
    const std::vector<BonePose> layered = skin.ComposePose(local, {{"Control", {0.f, 0.f, 45.f}}}, true);
    skin.UpdateLocalPose(baked, layered, vertices, bounds, changed);
    const float halfDiagonal = std::sqrt(.5f);
    return glm::length(vertices[0].position - glm::vec3(halfDiagonal, halfDiagonal, 0)) < 1e-5f;
}

static bool CheckCompiledCache(const std::filesystem::path& scratch)
{
    namespace fs = std::filesystem;
    using namespace MIKU;
    const fs::path directory = scratch / "cache";
    AnimationClip clip{1.f, {{"arm", {{0.f, {}}, {1.f, {{2.f, 0.f, 0.f}, BonePose{}.rotation}}}}}};
    const std::vector<std::string> joints{"root", "arm"};
    const auto build = [&]() { return CompiledAnimation::BuildCached(clip, joints, directory); };
    std::future<std::shared_ptr<const CompiledAnimation>> otherWriter = std::async(std::launch::async, build);
    if (!build() || !otherWriter.get() || !fs::is_directory(directory)) { return false; }
    const std::vector<fs::directory_entry> entries{fs::directory_iterator(directory), fs::directory_iterator()};
    if (entries.size() != 1 || entries.front().path().extension() != ".ozzcache") { return false; }
    const fs::path file = entries.front().path();
    const std::uintmax_t originalSize = fs::file_size(file);
    // If a cache hit rebuilds or rewrites the archive, the old timestamp will be lost.
    fs::last_write_time(file, fs::last_write_time(file) - std::chrono::hours(24));
    const fs::file_time_type older = fs::last_write_time(file);
    const std::shared_ptr<const CompiledAnimation> restored = build();
    std::vector<BonePose> pose;
    AnimationSampler player;
    if (!restored || fs::last_write_time(file) != older || !player.Sample(*restored, .5f, pose) ||
        pose.size() != 2 || std::abs(pose[1].translation.x - 1.f) > .001f) { return false; }
    fs::resize_file(file, originalSize / 2);
    if (!build() || fs::file_size(file) != originalSize) { return false; }
    {
        std::fstream damaged(file, std::ios::binary | std::ios::in | std::ios::out);
        char first = 0;
        damaged.read(&first, 1);
        damaged.seekp(0);
        damaged.put(first ^ 1);
    }
    fs::last_write_time(file, older);
    if (!build() || fs::last_write_time(file) == older) { return false; }

    const auto readFile = [&]() {
        std::ifstream input(file, std::ios::binary);
        return std::string(std::istreambuf_iterator<char>(input), {});
    };
    const std::string goodArchive = readFile();
    const auto checkRepair = [&](std::size_t offset) {
        std::string damaged = goodArchive;
        if (offset >= damaged.size()) { return false; }
        damaged[offset] = static_cast<char>(0xff);
        // Exercise the archive validator independently of the checksum.
        damaged.replace(0, 64, Sha256({file.stem().u8string(), std::string_view(damaged).substr(64)}));
        {
            std::ofstream output(file, std::ios::binary);
            output.write(damaged.data(), damaged.size());
            if (!output) { return false; }
        }
        return build() && readFile() == goodArchive;
    };
    // v7 prefix: envelope digest, endianness byte, type tag, then 14 32-bit header fields.
    constexpr std::size_t header = 64 + 1 + sizeof("ozz-animation");
    constexpr std::size_t firstKeyRatio = header + 14 * 4 + 2 * sizeof(float);
    constexpr std::size_t firstPredecessor = firstKeyRatio + 8; // Four padded joints, two translation keys each.
    if (!checkRepair(header + 3 * 4) || !checkRepair(header + 5 * 4) ||
        !checkRepair(firstKeyRatio) || !checkRepair(firstPredecessor)) { return false; }
    clip.tracks.front().keys.back().pose.translation.x = 4.f;
    const std::shared_ptr<const CompiledAnimation> edited = build();
    const std::shared_ptr<const CompiledAnimation> reordered = CompiledAnimation::BuildCached(clip, {"arm", "root"}, directory);
    if (!edited || !reordered || !player.Sample(*edited, .5f, pose) || std::abs(pose[1].translation.x - 2.f) > .001f ||
        !player.Sample(*reordered, .5f, pose) || std::abs(pose[0].translation.x - 2.f) > .001f ||
        std::distance(fs::directory_iterator(directory), fs::directory_iterator()) != 3) { return false; }
    // A regular file used as the cache directory exercises the non-writable fallback.
    return CompiledAnimation::BuildCached(clip, joints, file) != nullptr;
}

bool CheckAnimationClip(const std::filesystem::path& scratch)
{
    using namespace MIKU;
    const AnimationFrameGrid sourceFrames{2.f, 30}, bakedFrames{2.f, 60}, partial{.11f, 30};
    if (sourceFrames.LastFrame() != 60 || bakedFrames.LastFrame() != 120 ||
        sourceFrames.Time(15) != bakedFrames.Time(30) || sourceFrames.Nearest(.5f) != 15 ||
        partial.LastFrame() != 4 || partial.Nearest(.108f) != 4 || partial.Time(4) != partial.duration ||
        AnimationFrameGrid{1.1f, 120}.LastFrame() != 132) { return false; }
    if (!CheckCompiledCache(scratch)) { std::cerr << "Compiled animation cache regression\n"; return false; }
    const glm::quat raised = glm::angleAxis(glm::radians(90.f), glm::vec3(0.f, 0.f, 1.f));
    const AnimationClip wave{2.f, {{u8"右腕", {{0.f, {}}, {1.f, {{0.f, 2.f, 0.f}, raised}}, {2.f, {}}}}}};
    std::string error;
    const std::filesystem::path file = scratch / "Wave.anim";
    if (!CheckHelperSkinning()) { std::cerr << "Keyed control did not move the weighted helper branch correctly\n"; return false; }
    AnimationClip reopened;
    if (!wave.Save(file, &error) || !reopened.Load(file, &error)) { return false; }
    const std::vector<std::string> skeleton{u8"センター", u8"右腕", u8"左足"};
    const std::shared_ptr<const CompiledAnimation> clip = CompiledAnimation::Build(reopened, skeleton, &error);
    if (!clip || clip->Duration() != 2.f || clip->HasBakedConstraints()) { return false; }
    AnimationClip baked = wave;
    baked.constraintsBaked = true;
    baked.skeletonAsset = "Characters/Hero.skeleton";
    baked.sourceFrameRate = 30;
    baked.sampleRate = 60;
    baked.importSource = AnimationImportSource{"Content/Wave.vmd", "SourceAssets/Hero.pmx", "Content/Hero.gltf"};
    const std::filesystem::path bakedFile = scratch / "Baked.anim";
    AnimationClip loadedBake;
    if (!baked.Save(bakedFile, &error) || !loadedBake.Load(bakedFile, &error) || !loadedBake.constraintsBaked ||
        loadedBake.skeletonAsset != baked.skeletonAsset || loadedBake.sampleRate != 60 || loadedBake.sourceFrameRate != 30 ||
        !loadedBake.importSource || loadedBake.importSource->model != baked.importSource->model) { return false; }
    AnimationSampler first, second;
    std::vector<BonePose> a, b;
    if (!first.Sample(*clip, 1.f, a) || !second.Sample(*clip, .5f, b) ||
        a.size() != skeleton.size() || b.size() != skeleton.size()) { return false; }
    const BonePose authored = SampleBoneTrack(wave.tracks.front(), .5f);
    if (a[0].rotation != BonePose{}.rotation || a[2].translation != glm::vec3(0.f) ||
        std::abs(a[1].translation.y - 2.f) > .001f || std::abs(glm::dot(a[1].rotation, raised)) < .9999f ||
        glm::length(b[1].translation - authored.translation) > .001f || std::abs(glm::dot(b[1].rotation, authored.rotation)) < .9999f)
    {
        std::cerr << "Animation sampling disagrees with the named joint, instance time, or authored interpolation\n";
        return false;
    }
    if (!first.Sample(*clip, 2.f, a) || !first.Sample(*clip, .5f, a) || a[1].rotation != b[1].rotation ||
        a[1].translation != b[1].translation) { std::cerr << "Backward seek disagrees with direct sampling\n"; return false; }
    const std::shared_ptr<const CompiledAnimation> empty = CompiledAnimation::Build(AnimationClip{}, skeleton, &error);
    if (!empty || !first.Sample(*empty, 1.f, a) || a[1].rotation != BonePose{}.rotation || a[1].translation != glm::vec3(0.f))
    { std::cerr << "An empty clip retained data from the previous animation\n"; return false; }
    if (CompiledAnimation::Build(wave, {"unrelated"}, &error) || error.empty()) { return false; }
    AnimationClip invalid = wave;
    invalid.tracks.front().keys[1].time = 0.f;
    if (invalid.Save(file, &error) || !reopened.Load(file, &error)) { return false; }
    {
        std::ofstream broken(file);
        broken << R"({"version":1,"duration":1,"tracks":[{"bone":"wrist","keys":[{"time":0}]}]})";
    }
    if (reopened.Load(file, &error) || reopened.duration != 2.f || reopened.tracks.front().keys.size() != 3)
    { std::cerr << "Invalid motion replaced a previously loaded clip\n"; return false; }
    std::ofstream(file) << R"({"version":1,"duration":1,"tracks":[]})";
    if (!loadedBake.Load(file, &error) || !loadedBake.skeletonAsset.empty() || loadedBake.importSource ||
        loadedBake.sourceFrameRate || loadedBake.sampleRate != 30) { return false; }
    for (const char* metadata : {R"("sampleRate":0)", R"("sampleRate":-30)", R"("sampleRate":4294967297)",
         R"("sampleRate":30,"skeleton":"../bad.skeleton")", R"("sampleRate":30,"importSource":{})"})
    {
        std::ofstream(file) << "{\"version\":2,\"duration\":2,\"tracks\":[]," << metadata << "}";
        if (loadedBake.Load(file, &error) || loadedBake.duration != 1.f) { return false; }
    }
    return true;
}
