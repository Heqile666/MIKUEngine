#include "FileDialogs.h"
#include "Engine/AssetManagement/AssetFileExtensions.h"
#include "Engine/Project/ProjectDescriptor.h"
#include "Foundation/Log/Log.h"
#include "Foundation/Text/Unicode.h"
#include <Windows.h>
#include <commdlg.h>
#include <ole2.h>
#include <shobjidl.h>
#include <shlobj.h>
#include <wrl/client.h>
#include <algorithm>
#include <array>
#include <utility>
#include <vector>

// Consumers of the editor static library also receive the dialog import library.
#pragma comment(lib, "Comdlg32.lib")
#pragma comment(lib, "Ole32.lib")
#pragma comment(lib, "Shell32.lib")

namespace MIKU
{
    namespace
    {
        struct ShellApartment
        {
            const HRESULT result = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
            bool IsReady() const { return SUCCEEDED(result) || result == RPC_E_CHANGED_MODE; }
            ~ShellApartment() { if (SUCCEEDED(result)) { CoUninitialize(); } }
        };
    }

    bool ShowInFileExplorer(const std::filesystem::path& item, std::string& error)
    {
        std::error_code ec;
        const std::filesystem::path path = std::filesystem::canonical(item, ec);
        if (ec) { return Log::Error("Cannot locate " + item.u8string(), &error); }

        ShellApartment apartment;
        HRESULT result = apartment.result;
        if (apartment.IsReady())
        {
            PIDLIST_ABSOLUTE itemId = nullptr;
            result = SHParseDisplayName(path.c_str(), nullptr, &itemId, 0, nullptr);
            if (SUCCEEDED(result))
            {
                // With no child array, the shell opens the parent and selects this absolute item.
                result = SHOpenFolderAndSelectItems(itemId, 0, nullptr, 0);
            }
            CoTaskMemFree(itemId);
        }
        if (FAILED(result))
        {
            std::string message = fmt::format("Cannot show {} in File Explorer (0x{:08X}).",
                                              path.u8string(), static_cast<unsigned long>(result));
            if (result == E_ACCESSDENIED) { message += " Windows denied access to File Explorer."; }
            message += " Right-click the item to copy its path.";
            return Log::Error(std::move(message), &error);
        }
        error.clear();
        return true;
    }

    namespace Formats = AssetFileExtensions;
    using Extensions = std::vector<const char*>;

    static std::filesystem::path ChooseFile(void* owner, const std::filesystem::path& directory,
                                            const std::wstring& name, const wchar_t* title, const wchar_t* label,
                                            const Extensions& extensions, bool save, bool confirmOverwrite = true)
    {
        std::array<wchar_t, 32768> selected{};
        if (name.size() < selected.size()) { std::copy(name.begin(), name.end(), selected.begin()); }
        // Win32 expects label, NUL, semicolon-separated patterns, NUL, NUL.
        std::wstring patterns;
        for (const char* suffix : extensions)
        {
            if (!patterns.empty()) { patterns += L';'; }
            patterns += L'*';
            patterns += std::filesystem::u8path(suffix).wstring();
        }
        const auto filter = std::wstring(label) + L" (" + patterns + L")" + L'\0' + patterns + L'\0';
        const auto extension = std::filesystem::u8path(extensions.front() + 1).wstring();
        OPENFILENAMEW dialog{};
        dialog.lStructSize = sizeof(dialog);
        dialog.hwndOwner = static_cast<HWND>(owner);
        dialog.lpstrTitle = title;
        dialog.lpstrFilter = filter.c_str();
        dialog.lpstrDefExt = save || extensions.size() == 1 ? extension.c_str() : nullptr;
        dialog.lpstrFile = selected.data();
        dialog.nMaxFile = static_cast<DWORD>(selected.size());
        dialog.lpstrInitialDir = directory.empty() ? nullptr : directory.c_str();
        dialog.Flags = OFN_EXPLORER | OFN_NOCHANGEDIR | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY |
                       (save ? (confirmOverwrite ? OFN_OVERWRITEPROMPT : 0) : OFN_FILEMUSTEXIST);
        if (save ? GetSaveFileNameW(&dialog) : GetOpenFileNameW(&dialog)) { return selected.data(); }
        const DWORD error = CommDlgExtendedError();
        if (error) { MIKU_CORE_ERROR("Cannot show the file dialog (Windows error {})", error); }
        return {};
    }

    std::filesystem::path ChooseSceneFile(void* owner, const std::filesystem::path& contentRoot,
                                          const std::filesystem::path& currentFile, bool saveAs)
    {
        std::filesystem::path suggestion = currentFile.empty() ? L"Untitled" : currentFile.filename();
        suggestion.replace_extension(AssetFileExtensions::Map);
        return ChooseFile(owner, currentFile.empty() ? contentRoot : currentFile.parent_path(),
                          saveAs ? suggestion.wstring() : L"", saveAs ? L"Save Scene As" : L"Open Scene",
                          L"Map", {Formats::Map}, saveAs);
    }

    std::filesystem::path ChooseProjectFile(void* owner, const std::filesystem::path& initialDirectory)
    {
        return ChooseFile(owner, initialDirectory, L"", L"Open Project",
            L"Projects", {ProjectDescriptor::Extension, ProjectDescriptor::LegacyExtension}, false);
    }

    std::filesystem::path ChooseImportFile(void* owner, const std::filesystem::path& initialDirectory)
    {
        Extensions formats(std::begin(Formats::MeshExtensions), std::end(Formats::MeshExtensions));
        formats.insert(formats.end(), std::begin(Formats::TextureExtensions), std::end(Formats::TextureExtensions));
        formats.insert(formats.end(), {Formats::ShaderSource, Formats::Material, Formats::Skeleton, Formats::Animation,
                                       Formats::MmdMotion, Formats::Buffer, Formats::AudioLibrary, Formats::Wave});
        return ChooseFile(owner, initialDirectory, L"", L"Import Asset", L"Project assets", formats, false);
    }

    std::filesystem::path ChooseNewMaterialFile(void* owner, const std::filesystem::path& contentRoot,
                                                const std::string& slotName)
    {
        // A slot label is arbitrary UTF-8. Keep it in one filename and avoid Windows device names.
        auto stem = UTF8ToUTF16(slotName);
        for (auto& c : stem)
        {
            if (c < 32 || std::wstring_view(L"<>:\"/\\|?*").find(c) != std::wstring_view::npos) { c = L'_'; }
        }
        stem.erase(stem.find_last_not_of(L" .") + 1);
        const auto extension = std::filesystem::u8path(Formats::Material).wstring();
        const auto name = stem.empty() || stem.size() + 2 + extension.size() > 255 ? L"Material" : L"M_" + stem;
        return ChooseFile(owner, contentRoot, name + extension, L"Save Material As", L"Material", {Formats::Material}, true, false);
    }

    std::filesystem::path ChooseShaderFile(void* owner, const std::filesystem::path& initialDirectory)
    {
        return ChooseFile(owner, initialDirectory, L"", L"Choose Project Shader",
            L"Shaders", {Formats::ShaderSource}, false);
    }

    std::filesystem::path ChooseAnimationFile(void* owner, const std::filesystem::path& directory,
                                              const std::filesystem::path& suggested, bool save)
    {
        return ChooseFile(owner, directory, suggested.filename().wstring(), save ? L"Save Animation Clip" : L"Open Animation Clip",
            L"Animation clips", {Formats::Animation}, save);
    }

    std::filesystem::path ChooseMmdModel(void* owner, const std::filesystem::path& directory)
    {
        return ChooseFile(owner, directory, L"", L"Select the Source PMX Model", L"MMD models", {Formats::MmdModel}, false);
    }

    std::filesystem::path ChooseMmdMotion(void* owner, const std::filesystem::path& directory)
    {
        return ChooseFile(owner, directory, L"", L"Select MMD Motion", L"MMD motions", {Formats::MmdMotion}, false);
    }

    std::filesystem::path ChooseBufferFile(void* owner, const std::filesystem::path& initialDirectory)
    {
        return ChooseFile(owner, initialDirectory, L"", L"Choose Shader Buffer", L"Buffers", {Formats::Buffer}, false);
    }

    std::filesystem::path ChooseTextureFile(void* owner, const std::filesystem::path& initialDirectory)
    {
        return ChooseFile(owner, initialDirectory, L"", L"Choose Project Texture",
            L"Textures", Extensions(std::begin(Formats::TextureExtensions), std::end(Formats::TextureExtensions)), false);
    }

    std::filesystem::path ChooseProjectLocation(void* owner, const std::filesystem::path& current)
    {
        ShellApartment apartment;
        if (!apartment.IsReady()) { return {}; }
        Microsoft::WRL::ComPtr<IFileOpenDialog> picker;
        if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&picker)))) { return {}; }
        FILEOPENDIALOGOPTIONS options{};
        if (FAILED(picker->GetOptions(&options)) ||
            FAILED(picker->SetOptions(options | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST))) { return {}; }
        picker->SetTitle(L"Choose a project location");
        Microsoft::WRL::ComPtr<IShellItem> start;
        if (SUCCEEDED(SHCreateItemFromParsingName(current.c_str(), nullptr, IID_PPV_ARGS(&start)))) { picker->SetFolder(start.Get()); }
        Microsoft::WRL::ComPtr<IShellItem> item;
        PWSTR selected = nullptr;
        if (FAILED(picker->Show(static_cast<HWND>(owner))) || FAILED(picker->GetResult(&item)) || FAILED(item->GetDisplayName(SIGDN_FILESYSPATH, &selected))) { return {}; }
        const std::filesystem::path result(selected);
        CoTaskMemFree(selected);
        return result;
    }
}
