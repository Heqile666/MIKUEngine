// ============================================================
//  MikuEditorLauncher —— 极薄可执行入口（对齐 Horizon 的 Launcher）
//  仅负责调用编辑器入口 MikuEditorMain
// ============================================================
#include "Editor/MikuEditorModule.h"
#include <filesystem>
#include <vector>

int wmain(int argc, wchar_t** argv)
{
    std::vector<std::string> utf8;
    std::vector<char*> arguments;
    utf8.reserve(argc);
    for (int i = 0; i < argc; ++i) { utf8.push_back(std::filesystem::path(argv[i]).u8string()); }
    for (std::string& argument : utf8) { arguments.push_back(argument.data()); }
    return MikuEditorMain(argc, arguments.data());
}
