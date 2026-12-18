#pragma once
#include <filesystem>
#include <string>

namespace MIKU
{
    bool ShowInFileExplorer(const std::filesystem::path& item, std::string& error);
    std::filesystem::path ChooseProjectFile(void* owner, const std::filesystem::path& initialDirectory);
    std::filesystem::path ChooseProjectLocation(void* owner, const std::filesystem::path& current);
    std::filesystem::path ChooseImportFile(void* owner, const std::filesystem::path& initialDirectory);
    std::filesystem::path ChooseNewMaterialFile(void* owner, const std::filesystem::path& contentRoot,
                                                const std::string& slotName);
    std::filesystem::path ChooseShaderFile(void* owner, const std::filesystem::path& initialDirectory);
    std::filesystem::path ChooseBufferFile(void* owner, const std::filesystem::path& initialDirectory);
    std::filesystem::path ChooseTextureFile(void* owner, const std::filesystem::path& initialDirectory);
    std::filesystem::path ChooseAnimationFile(void* owner, const std::filesystem::path& directory, const std::filesystem::path& suggested, bool save);
    std::filesystem::path ChooseMmdModel(void* owner, const std::filesystem::path& directory);
    std::filesystem::path ChooseMmdMotion(void* owner, const std::filesystem::path& directory);
    // Returns an empty path if the user cancels the native dialog.
    std::filesystem::path ChooseSceneFile(void* owner, const std::filesystem::path& contentRoot,
                                          const std::filesystem::path& currentFile, bool saveAs);
}
