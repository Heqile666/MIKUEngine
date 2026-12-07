#include "SceneFileDialog.h"
#include "Engine/AssetManagement/AssetFileExtensions.h"
#include "Foundation/Log/Log.h"
#include <Windows.h>
#include <commdlg.h>
#include <ole2.h>
#include <shobjidl.h>
#include <shlobj.h>
#include <wrl/client.h>
#include <algorithm>
#include <array>
#include <utility>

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

    static std::filesystem::path ChooseFile(void* owner, const std::filesystem::path& directory,
                                            const std::wstring& name, const wchar_t* title, const wchar_t* filter,
                                            const wchar_t* extension, bool save)
    {
        std::array<wchar_t, 32768> selected{};
        if (name.size() < selected.size()) { std::copy(name.begin(), name.end(), selected.begin()); }
        OPENFILENAMEW dialog{};
        dialog.lStructSize = sizeof(dialog);
        dialog.hwndOwner = static_cast<HWND>(owner);
        dialog.lpstrTitle = title;
        dialog.lpstrFilter = filter;
        dialog.lpstrDefExt = extension;
        dialog.lpstrFile = selected.data();
        dialog.nMaxFile = static_cast<DWORD>(selected.size());
        dialog.lpstrInitialDir = directory.empty() ? nullptr : directory.c_str();
        dialog.Flags = OFN_EXPLORER | OFN_NOCHANGEDIR | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY |
                       (save ? OFN_OVERWRITEPROMPT : OFN_FILEMUSTEXIST);
        if (save ? GetSaveFileNameW(&dialog) : GetOpenFileNameW(&dialog)) { return selected.data(); }
        const DWORD error = CommDlgExtendedError();
        if (error) { MIKU_CORE_ERROR("Cannot show the file dialog (Windows error {})", error); }
        return {};
    }

    std::filesystem::path ChooseSceneFile(void* owner, const std::filesystem::path& contentRoot,
                                          const std::filesystem::path& currentFile, bool saveAs)
    {
        std::filesystem::path suggestion = currentFile.empty() ? L"Untitled" : currentFile.filename();
        suggestion.replace_extension(AssetFileExtensions::Scene);
        return ChooseFile(owner, currentFile.empty() ? contentRoot : currentFile.parent_path(),
                          saveAs ? suggestion.wstring() : L"", saveAs ? L"Save Scene As" : L"Open Scene",
                          saveAs ? L"Scene (*.scene)\0*.scene\0" : L"Scenes (*.scene;*.mikuscene)\0*.scene;*.mikuscene\0", L"scene", saveAs);
    }

    std::filesystem::path ChooseProjectFile(void* owner, const std::filesystem::path& initialDirectory)
    {
        return ChooseFile(owner, initialDirectory, L"", L"Open Project",
            L"Projects (*.project;*.mikuproject)\0*.project;*.mikuproject\0", L"project", false);
    }

    std::filesystem::path ChooseImportFile(void* owner, const std::filesystem::path& initialDirectory)
    {
        return ChooseFile(owner, initialDirectory, L"", L"Import Asset",
            L"Project assets\0*.gltf;*.glb;*.json;*.png;*.jpeg;*.jpg;*.tga;*.hlsl;*.shader;*.mikushader;*.skeleton;*.anim;*.vmd\0", nullptr, false);
    }

    std::filesystem::path ChooseShaderFile(void* owner, const std::filesystem::path& initialDirectory)
    {
        return ChooseFile(owner, initialDirectory, L"", L"Choose Project Shader",
            L"Surface shaders (*.hlsl;*.shader;*.mikushader)\0*.hlsl;*.shader;*.mikushader\0", L"hlsl", false);
    }

    std::filesystem::path ChooseAnimationFile(void* owner, const std::filesystem::path& directory,
                                              const std::filesystem::path& suggested, bool save)
    {
        return ChooseFile(owner, directory, suggested.filename().wstring(), save ? L"Save Animation Clip" : L"Open Animation Clip",
            L"Animation clips (*.anim)\0*.anim\0", L"anim", save);
    }

    std::filesystem::path ChooseMmdModel(void* owner, const std::filesystem::path& directory)
    {
        return ChooseFile(owner, directory, L"", L"Select the Source PMX Model", L"MMD models (*.pmx)\0*.pmx\0", L"pmx", false);
    }

    std::filesystem::path ChooseMmdMotion(void* owner, const std::filesystem::path& directory)
    {
        return ChooseFile(owner, directory, L"", L"Select MMD Motion", L"MMD motions (*.vmd)\0*.vmd\0", L"vmd", false);
    }

    std::filesystem::path ChooseTextureFile(void* owner, const std::filesystem::path& initialDirectory)
    {
        return ChooseFile(owner, initialDirectory, L"", L"Choose Project Texture",
            L"Textures (*.png;*.jpg;*.jpeg;*.tga)\0*.png;*.jpg;*.jpeg;*.tga\0", nullptr, false);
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
