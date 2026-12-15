#include "MmdMotionImport.h"
#include "Engine/AssetManagement/AssetFileExtensions.h"
#include "Engine/AssetManagement/SceneAsset.h"
#include <Windows.h>
#include <objbase.h>
#include <wrl/wrappers/corewrappers.h>
#include <algorithm>
#include <system_error>

namespace MIKU
{
    namespace fs = std::filesystem;
    using Microsoft::WRL::Wrappers::FileHandle;

    bool ReadAnimationFileTime(const fs::path& file, std::optional<fs::file_time_type>& stamp, std::string& error)
    {
        stamp.reset();
        std::error_code ec;
        if (fs::exists(file, ec)) { stamp = fs::last_write_time(file, ec); }
        if (ec) { error = "Cannot inspect " + file.u8string() + ": " + ec.message(); return false; }
        return true;
    }

    fs::path FindSourcePmx(const fs::path& directory, const fs::path& targetModel)
    {
        std::error_code ec;
        fs::path candidate;
        std::size_t count = 0;
        for (fs::directory_iterator it(directory, ec), end; !ec && it != end; it.increment(ec))
        {
            const fs::path& path = it->path();
            if (!AssetFileExtensions::Equals(path.extension().u8string(), ".pmx") || !it->is_regular_file(ec)) { continue; }
            if (CompareStringOrdinal(path.stem().c_str(), -1, targetModel.stem().c_str(), -1, TRUE) == CSTR_EQUAL) { return path; }
            ++count;
            candidate = path;
        }
        return !ec && count == 1 ? candidate : fs::path{};
    }

    bool ResolveMmdReimport(const AnimationClip& clip, const fs::path& projectRoot, const fs::path& contentRoot,
                            MmdImportRequest& request, std::string& error)
    {
        if (!clip.importSource)
        { error = "This clip has no recorded import source. Use Import VMD to create a source-backed clip."; return false; }
        if (clip.sourceFrameRate != 30 || (clip.sampleRate != 30 && clip.sampleRate != 60 && clip.sampleRate != 120))
        { error = "MMD reimport requires a 30 fps source and a bake rate of 30, 60 or 120 fps."; return false; }
        const auto resolve = [&](const std::string& reference, const char* label, fs::path& file)
        {
            const fs::path path = fs::u8path(reference);
            if (path.empty() || (!path.is_absolute() && (path.has_root_path() || *path.lexically_normal().begin() == "..")))
            { error = std::string("Invalid ") + label + " source path: " + reference; return false; }
            const fs::path candidate = path.is_absolute() ? path : projectRoot / path;
            std::error_code ec;
            file = fs::canonical(candidate, ec);
            if (ec || !fs::is_regular_file(file, ec))
            { error = std::string("Missing ") + label + ": " + candidate.u8string(); return false; }
            return true;
        };
        MmdImportRequest restored;
        const AnimationImportSource& source = *clip.importSource;
        if (!resolve(source.motion, "VMD motion", restored.motion) || !resolve(source.model, "PMX model", restored.model) ||
            !resolve(source.targetMesh, "target mesh", restored.targetMesh)) { return false; }
        const fs::path relative = restored.targetMesh.lexically_relative(contentRoot);
        if (relative.empty() || relative.has_root_path() || *relative.begin() == "..")
        { error = "The recorded target mesh must belong to this project's content directory."; return false; }
        restored.projectRoot = projectRoot;
        restored.contentRoot = contentRoot;
        restored.sampleRate = clip.sampleRate;
        request = std::move(restored);
        error.clear();
        return true;
    }

    static std::string RunConverter(const fs::path& executable, const MmdImportRequest& request,
                                    const fs::path& destination, const std::atomic_bool& cancelled)
    {
        // An extra "." in directory arguments also keeps volume roots from ending with a quoted backslash.
        std::wstring command = L"\"" + executable.wstring() + L"\" --model \"" + request.model.wstring() +
            L"\" --motion \"" + request.motion.wstring() + L"\" --target \"" + request.targetMesh.wstring() +
            L"\" --output \"" + destination.wstring() + L"\" --project-root \"" + (request.projectRoot / L".").wstring() +
            L"\" --content-root \"" + (request.contentRoot / L".").wstring() + L"\" --sample-rate " + std::to_wstring(request.sampleRate);
        SECURITY_ATTRIBUTES inheritable{sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE};
        HANDLE read = nullptr, write = nullptr;
        if (!CreatePipe(&read, &write, &inheritable, 0)) { return "Cannot create the motion import log pipe."; }
        FileHandle reader(read), writer(write);
        if (!SetHandleInformation(reader.Get(), HANDLE_FLAG_INHERIT, 0)) { return "Cannot prepare the motion import log pipe."; }
        FileHandle input(CreateFileW(L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, &inheritable, OPEN_EXISTING, 0, nullptr));
        if (!input.IsValid()) { return "Cannot prepare the motion importer input stream."; }
        STARTUPINFOW startup{};
        startup.cb = sizeof(startup);
        startup.dwFlags = STARTF_USESTDHANDLES;
        startup.hStdInput = input.Get();
        startup.hStdOutput = startup.hStdError = writer.Get();
        PROCESS_INFORMATION process{};
        if (!CreateProcessW(executable.c_str(), command.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW,
                            nullptr, executable.parent_path().c_str(), &startup, &process))
        { return "Cannot start " + executable.u8string() + ": " + std::system_category().message(GetLastError()); }
        FileHandle child(process.hProcess), thread(process.hThread);
        writer.Close();
        constexpr size_t retainedBytes = 4096;
        std::string diagnostic;
        char buffer[2048];
        for (;;)
        {
            DWORD available = 0;
            DWORD count = 0;
            if (PeekNamedPipe(reader.Get(), nullptr, 0, nullptr, &available, nullptr) && available &&
                ReadFile(reader.Get(), buffer, (std::min)(available, static_cast<DWORD>(sizeof(buffer))), &count, nullptr))
            {
                diagnostic.append(buffer, count);
                if (diagnostic.size() > retainedBytes) { diagnostic.erase(0, diagnostic.size() - retainedBytes); }
                continue;
            }
            const DWORD state = WaitForSingleObject(child.Get(), 30);
            if (state == WAIT_OBJECT_0)
            {
                if (PeekNamedPipe(reader.Get(), nullptr, 0, nullptr, &available, nullptr) && available) { continue; }
                break;
            }
            if (state == WAIT_FAILED) { return "Cannot wait for the motion importer."; }
            if (cancelled.load())
            {
                TerminateProcess(child.Get(), ERROR_CANCELLED);
                WaitForSingleObject(child.Get(), INFINITE);
                return "MMD motion import cancelled.";
            }
        }
        DWORD code = 0;
        if (!GetExitCodeProcess(child.Get(), &code))
        { return "Cannot read the motion importer exit status."; }
        if (code == 0) { return {}; }
        return "MMD import failed (" + std::to_string(code) + ").\n" + diagnostic;
    }

    MmdImportResult ImportMmdMotion(const fs::path& executable, const MmdImportRequest& request,
                                    const std::atomic_bool& cancelled)
    {
        MmdImportResult result;
        std::error_code ec;
        GUID id{};
        wchar_t name[40]{};
        const fs::path scratchDirectory = request.projectRoot / "Saved" / "MmdImport";
        fs::create_directories(scratchDirectory, ec);
        if (ec || FAILED(CoCreateGuid(&id)) || !StringFromGUID2(id, name, 40))
        { result.error = "Cannot prepare a temporary MMD import directory."; return result; }
        const fs::path directory = scratchDirectory / name;
        if (!fs::create_directory(directory, ec))
        { result.error = "Cannot create the temporary MMD import directory " + directory.u8string() + ": " + ec.message(); return result; }
        fs::path file = directory / "motion";
        file.replace_extension(AnimationClipExtension);
        result.error = RunConverter(executable, request, file, cancelled);
        if (result.error.empty() && result.clip.Load(file, &result.error) && !result.clip.skeletonAsset.empty())
        {
            // A changed mesh may still have an older GPU copy in the open world. Validate the freshly baked
            // motion against the on-disk mesh and its declared reference pose before publishing it.
            const std::optional<SceneAsset> target = SceneAsset::Load(request.targetMesh, &result.error);
            if (target && (!target->skeleton || target->skeletonAsset != result.clip.skeletonAsset))
            { result.error = "The target mesh skeleton changed while importing. Retry the import."; }
        }
        // The directory was created exclusively for this job; cancellation may leave a converter temp file.
        fs::remove_all(directory, ec);
        return result;
    }
}
