#include "WindowSystem.h"
#include "Foundation/Log/Log.h"
#define GLFW_INCLUDE_NONE
#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3.h>
#include <GLFW/glfw3native.h>
#include <dwmapi.h>
#include <limits>
#pragma comment(lib, "Dwmapi.lib")


namespace MIKU
{
    bool GLFWInit()
    {
        glfwSetErrorCallback([](int code, const char* message) { MIKU_CORE_ERROR("GLFW {}: {}", code, message); });
        return glfwInit() == GLFW_TRUE;
    }
    void GLFWExit() { glfwTerminate(); }

    Window::Window(const WindowCreateInfo* info)
    {
        if (!info || !info->title || !info->width || !info->height ||
            info->width > uint32_t((std::numeric_limits<int>::max)()) || info->height > uint32_t((std::numeric_limits<int>::max)()))
        { Log::Error("Invalid window description"); return; }
        glfwDefaultWindowHints();
        glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
        glfwWindowHint(GLFW_VISIBLE, info->visible ? GLFW_TRUE : GLFW_FALSE);
        handle = glfwCreateWindow(int(info->width), int(info->height), info->title, nullptr, nullptr);
        if (!handle) { Log::Error("Cannot create editor window"); return; }
        shown = info->visible;
        const BOOL darkTitleBar = TRUE;
        DwmSetWindowAttribute(glfwGetWin32Window(handle), DWMWA_USE_IMMERSIVE_DARK_MODE, &darkTitleBar, sizeof(darkTitleBar));
        UpdateFramebufferSize();
    }
    Window::~Window() { if (handle) { glfwDestroyWindow(handle); } }
    void Window::SetTitle(const char* title) { if (handle) { glfwSetWindowTitle(handle,title); } }
    void Window::Show()
    {
        if (handle && !shown) { glfwShowWindow(handle); shown = true; }
    }
    void Window::UpdateFramebufferSize()
    {
        int w = 0, h = 0;
        glfwGetFramebufferSize(handle, &w, &h);
        width = w > 0 ? uint32_t(w) : 0;
        height = h > 0 ? uint32_t(h) : 0;
    }
    void Window::ProcessEvents() { if (handle) { glfwPollEvents(); UpdateFramebufferSize(); } }
    bool Window::ShouldClose() const { return !handle || glfwWindowShouldClose(handle) == GLFW_TRUE; }
    void Window::CancelClose() { if (handle) { glfwSetWindowShouldClose(handle, GLFW_FALSE); } }
    WindowState Window::GetState() const
    {
        if (!handle || !width || !height || glfwGetWindowAttrib(handle, GLFW_ICONIFIED)) { return WindowState::Minimized; }
        return glfwGetWindowAttrib(handle, GLFW_MAXIMIZED) ? WindowState::Maximized : WindowState::Normal;
    }
    uint64_t Window::GetNativeHandle() const { return handle ? reinterpret_cast<uint64_t>(glfwGetWin32Window(handle)) : 0; }
    bool Window::SetWindowSize(uint32_t w, uint32_t h)
    {
        if (!handle || !w || !h || w > uint32_t((std::numeric_limits<int>::max)()) || h > uint32_t((std::numeric_limits<int>::max)()))
        { return Log::Error("Invalid window size"); }
        glfwSetWindowSize(handle, int(w), int(h));
        UpdateFramebufferSize();
        return true;
    }
}
