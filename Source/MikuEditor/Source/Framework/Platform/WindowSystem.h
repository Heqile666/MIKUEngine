#pragma once
#include <cstdint>

struct GLFWwindow;

namespace MIKU
{
    struct WindowCreateInfo
    {
        uint32_t width = 1280;
        uint32_t height = 720;
        const char* title = "MikuEditor";
        bool visible = true;
    };

    enum class WindowState { Normal, Minimized, Maximized };

    class Window
    {
    public:
        explicit Window(const WindowCreateInfo* info);
        ~Window();
        Window(const Window&) = delete;
        Window& operator=(const Window&) = delete;
        void ProcessEvents();
        bool ShouldClose() const;
        void CancelClose();
        uint32_t GetWidth() const { return width; }
        uint32_t GetHeight() const { return height; }
        WindowState GetState() const;
        uint64_t GetNativeHandle() const;
        GLFWwindow* GetGLFWwindow() const { return handle; }
        bool SetWindowSize(uint32_t width, uint32_t height);
        void SetTitle(const char* title);
        void Show();
    private:
        void UpdateFramebufferSize();
        GLFWwindow* handle = nullptr;
        uint32_t width = 0;
        uint32_t height = 0;
        bool shown = false;
    };

    bool GLFWInit();
    void GLFWExit();
}
