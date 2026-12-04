#include "MotionBaker.h"
#include <Saba/Model/MMD/PMXModel.h>
#include <Saba/Model/MMD/VMDAnimation.h>
#include <Saba/Model/MMD/VMDFile.h>
#include <Windows.h>
#include <charconv>
#include <fstream>
#include <iostream>
#include <map>
#include <string_view>

namespace
{
    namespace fs = std::filesystem;

    fs::path RelativeInside(const fs::path& absolute, const fs::path& root)
    {
        if (root.empty()) { return {}; }
        const fs::path relative = absolute.lexically_relative(root);
        return !relative.empty() && !relative.has_root_path() && *relative.begin() != ".." ? relative : fs::path{};
    }

    bool RecordSource(const fs::path& input, const fs::path& project, const char* field, nlohmann::json& recipe)
    {
        std::error_code ec;
        const fs::path absolute = fs::canonical(input, ec);
        if (ec || !fs::is_regular_file(absolute, ec))
        { std::cerr << "Missing " << field << " file: " << input.u8string() << '\n'; return false; }
        const fs::path relative = RelativeInside(absolute, project);
        recipe[field] = (relative.empty() ? absolute : relative).generic_u8string();
        return true;
    }

    bool ParseCount(const fs::path& argument, std::uint64_t& value)
    {
        const std::string number = argument.u8string();
        const char* end = number.data() + number.size();
        const std::from_chars_result parsed = std::from_chars(number.data(), end, value);
        return parsed.ec == std::errc{} && parsed.ptr == end && value > 0;
    }

    bool WriteClip(const fs::path& output, const nlohmann::json& clip)
    {
        std::error_code error;
        const fs::path directory = fs::absolute(output, error).parent_path();
        if (error || !fs::is_directory(directory, error))
        { std::cerr << "Select an existing output directory.\n"; return false; }
        wchar_t temporaryName[MAX_PATH];
        if (!GetTempFileNameW(directory.c_str(), L"mmd", 0, temporaryName))
        { std::cerr << "Cannot create a temporary animation file in the output directory (Windows error " << GetLastError() << ").\n"; return false; }
        std::ofstream stream(fs::path(temporaryName), std::ios::binary | std::ios::trunc);
        stream << clip << '\n';
        stream.close();
        if (!stream || !MoveFileExW(temporaryName, output.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
        {
            fs::remove(temporaryName, error);
            std::cerr << "Cannot commit the output animation file.\n";
            return false;
        }
        return true;
    }
}

int RunImporter(int argc, wchar_t** argv)
{
    const char* usage = "MmdMotionImporter --model source.pmx --motion dance.vmd --target mesh.gltf|mesh.glb "
                        "--output dance.anim [--sample-rate 30|60|120] [--max-joint-samples count] "
                        "[--project-root directory --content-root directory]\n";
    if (argc < 9 || argc % 2 == 0) { std::cerr << usage; return 1; }
    std::map<std::wstring_view, fs::path> files;
    for (int index = 1; index < argc; index += 2)
    {
        const std::wstring_view option(argv[index]);
        if ((option != L"--model" && option != L"--motion" && option != L"--target" && option != L"--output" &&
             option != L"--max-joint-samples" && option != L"--sample-rate" && option != L"--project-root" &&
             option != L"--content-root") || !files.emplace(option, argv[index + 1]).second)
        { std::cerr << usage; return 1; }
    }
    if (!files.count(L"--model") || !files.count(L"--motion") || !files.count(L"--target") || !files.count(L"--output"))
    { std::cerr << usage; return 1; }
    std::uint64_t maxJointSamples = 64'000'000;
    if (files.count(L"--max-joint-samples") && !ParseCount(files.at(L"--max-joint-samples"), maxJointSamples))
    { std::cerr << "--max-joint-samples requires a positive integer.\n"; return 1; }
    std::uint64_t sampleRate = 60;
    if (files.count(L"--sample-rate") && (!ParseCount(files.at(L"--sample-rate"), sampleRate) ||
        (sampleRate != 30 && sampleRate != 60 && sampleRate != 120)))
    { std::cerr << "--sample-rate must be 30, 60 or 120.\n"; return 1; }

    fs::path project, content;
    std::error_code ec;
    if (files.count(L"--project-root") != files.count(L"--content-root")) { std::cerr << usage; return 1; }
    if (files.count(L"--project-root"))
    {
        project = fs::canonical(files.at(L"--project-root"), ec);
        if (ec || !fs::is_directory(project, ec)) { std::cerr << "Cannot resolve the project directory.\n"; return 1; }
        content = fs::canonical(files.at(L"--content-root"), ec);
        if (ec || !fs::is_directory(content, ec) || RelativeInside(content, project).empty())
        { std::cerr << "Expected the content directory inside the project.\n"; return 1; }
        const fs::path mesh = fs::canonical(files.at(L"--target"), ec);
        if (ec || RelativeInside(mesh, content).empty()) { std::cerr << "Expected the target mesh inside project content.\n"; return 1; }
    }
    const fs::path& output = files.at(L"--output");
    if (_wcsicmp(output.extension().c_str(), L".anim") != 0) { std::cerr << "Output must use the .anim extension.\n"; return 1; }

    const std::string modelPath = files.at(L"--model").u8string();
    const std::string motionPath = files.at(L"--motion").u8string();
    nlohmann::json recipe;
    if (!RecordSource(files.at(L"--motion"), project, "motion", recipe) ||
        !RecordSource(files.at(L"--model"), project, "model", recipe) ||
        !RecordSource(files.at(L"--target"), project, "targetMesh", recipe)) { return 1; }
    const std::shared_ptr<saba::PMXModel> model = std::make_shared<saba::PMXModel>();
    saba::VMDFile motion{};
    if (!saba::ReadVMDFile(&motion, motionPath.c_str())) { std::cerr << "Failed to read the VMD.\n"; return 1; }
    if (!model->Load(modelPath, {})) { std::cerr << "Failed to load the original PMX.\n"; return 1; }
    mmdtool::TargetSkeleton target;
    if (!mmdtool::LoadTargetSkeleton(files.at(L"--target"), *model, target)) { return 1; }
    std::uint32_t lastFrame = 0;
    if (!mmdtool::PrepareMotion(motion, *model, lastFrame)) { return 1; }
    saba::VMDAnimation animation;
    if (!animation.Create(model) || !animation.Add(motion)) { std::cerr << "Cannot bind VMD to PMX.\n"; return 1; }
    nlohmann::json clip;
    if (!mmdtool::BakeMotion(*model, animation, target, lastFrame, static_cast<unsigned>(sampleRate), maxJointSamples, clip)) { return 1; }
    clip["importSource"] = std::move(recipe);
    if (!content.empty() && !target.skeletonFile.empty())
    {
        const fs::path skeleton = fs::canonical(target.skeletonFile, ec);
        const fs::path key = RelativeInside(skeleton, content);
        if (ec || key.empty() || !fs::is_regular_file(skeleton, ec))
        { std::cerr << "The target .skeleton asset is missing or outside project content: " << target.skeletonFile.u8string() << '\n'; return 1; }
        clip["skeleton"] = key.generic_u8string();
    }
    if (!WriteClip(output, clip)) { return 1; }
    std::cout << "Baked " << clip["tracks"].size() << " tracks from " << target.bones.size() << " joints; "
              << model->GetIKManager()->GetIKSolverCount() << " IK chains, unit scale " << target.unitScale
              << ", duration " << clip["duration"] << " seconds.\n";
    return 0;
}

int wmain(int argc, wchar_t** argv)
{
    try { return RunImporter(argc, argv); }
    catch (const std::exception& error) { std::cerr << "Motion import failed: " << error.what() << '\n'; return 1; }
}
