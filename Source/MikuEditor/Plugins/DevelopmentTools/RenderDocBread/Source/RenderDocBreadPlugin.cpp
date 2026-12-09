#include "RenderDocBreadPlugin.h"
#include <renderdoc_app.h>
#include <Windows.h>
#include <chrono>
#include <iterator>

namespace MIKU::RenderDocBreadPlugin
{
    namespace
    {
        constexpr wchar_t GuiPath[] = L"Tools/RenderDocBread/RenderDocBread.exe";
        RENDERDOC_API_1_5_0* captureApi = nullptr;
        std::string loadError;
        DWORD launchingPid = 0;
        std::chrono::steady_clock::time_point launchedAt;

        bool WaitingForConnection()
        {
            // A cold start of the full portable bundle can take over a minute.
            if (!launchingPid || std::chrono::steady_clock::now() - launchedAt > std::chrono::minutes(2)) { return false; }
            HANDLE process = OpenProcess(SYNCHRONIZE, FALSE, launchingPid);
            if (!process) { return false; }
            const bool running = WaitForSingleObject(process, 0) == WAIT_TIMEOUT;
            CloseHandle(process);
            return running;
        }
    }

    void Initialize(const std::filesystem::path& executableDirectory, bool enableCapture)
    {
        if (captureApi) { return; }
        HMODULE module = GetModuleHandleW(L"renderdoc.dll");
        if (!module && !enableCapture)
        {
            loadError = "GPU capture is disabled. Restart the editor with --renderdoc to attach RenderDocBread, or launch it standalone.";
            return;
        }
        const std::filesystem::path gui = executableDirectory / GuiPath;
        const std::filesystem::path directory = gui.parent_path();
        const std::filesystem::path library = directory / "renderdoc.dll";
        std::error_code ec;
        if (!std::filesystem::is_regular_file(gui, ec) ||
            !std::filesystem::is_regular_file(directory / "RenderDocBread.portable", ec))
        {
            loadError = "RenderDocBread is missing from " + directory.u8string() + ". Rebuild or reinstall the editor, then restart it.";
            return;
        }

        const bool alreadyLoaded = module != nullptr;
        if (alreadyLoaded)
        {
            wchar_t loadedFile[32768]{};
            const DWORD length = GetModuleFileNameW(module, loadedFile, static_cast<DWORD>(std::size(loadedFile)));
            if (!length || length >= std::size(loadedFile) || !std::filesystem::equivalent(loadedFile, library, ec))
            {
                loadError = "Another RenderDoc runtime is already attached. Launch the editor directly to use the bundled RenderDocBread.";
                return;
            }
        }
        else
        {
            // The graphics hooks must stay resident until process exit.
            module = LoadLibraryExW(library.c_str(), nullptr, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
            if (!module)
            {
                const DWORD code = GetLastError();
                loadError = "Could not load " + library.u8string() + " (Windows error " + std::to_string(code) + ").";
                return;
            }
        }

        const pRENDERDOC_GetAPI getApi = reinterpret_cast<pRENDERDOC_GetAPI>(GetProcAddress(module, "RENDERDOC_GetAPI"));
        void* api = nullptr;
        if (!getApi || !getApi(eRENDERDOC_API_Version_1_5_0, &api) || !api)
        {
            loadError = "The bundled RenderDocBread capture DLL does not provide RenderDoc API 1.5.0.";
            return;
        }
        captureApi = static_cast<RENDERDOC_API_1_5_0*>(api);
        if (!alreadyLoaded) { captureApi->MaskOverlayBits(0, 0); }
        loadError.clear();
    }

    bool LaunchStandalone(const std::filesystem::path& executableDirectory, std::string& error)
    {
        error.clear();
        if (!executableDirectory.is_absolute())
        {
            error = "Cannot locate the editor directory to launch RenderDocBread.";
            return false;
        }
        const std::filesystem::path gui = executableDirectory / GuiPath;
        std::wstring commandLine = L"\"" + gui.wstring() + L"\"";
        STARTUPINFOW startup{};
        startup.cb = sizeof(startup);
        PROCESS_INFORMATION process{};
        if (!CreateProcessW(gui.c_str(), commandLine.data(), nullptr, nullptr, FALSE, 0,
                            nullptr, gui.parent_path().c_str(), &startup, &process))
        {
            const DWORD code = GetLastError();
            error = "Could not launch " + gui.u8string() + " (Windows error " + std::to_string(code) + ").";
            return false;
        }
        CloseHandle(process.hThread);
        CloseHandle(process.hProcess);
        return true;
    }

    bool Open(std::string& error)
    {
        error.clear();
        if (!captureApi)
        {
            error = loadError.empty() ? "RenderDocBread has not been initialized." : loadError;
            return false;
        }
        if (captureApi->IsTargetControlConnected())
        {
            launchingPid = 0;
            if (captureApi->ShowReplayUI()) { return true; }
            error = "RenderDocBread is connected but its window could not be raised.";
            return false;
        }
        if (WaitingForConnection()) { return true; }
        // The Bread DLL resolves its own adjacent RenderDocBread.exe and connects it to this process.
        launchingPid = captureApi->LaunchReplayUI(1, nullptr);
        if (!launchingPid)
        {
            error = "Could not launch RenderDocBread.exe from the editor's Tools/RenderDocBread directory.";
            return false;
        }
        launchedAt = std::chrono::steady_clock::now();
        return true;
    }
}
