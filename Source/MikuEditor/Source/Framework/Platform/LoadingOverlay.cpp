#include "LoadingOverlay.h"
#include "WindowSystem.h"
#include "Foundation/Log/Log.h"
#define NOMINMAX
#include <Windows.h>
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace MIKU
{
    namespace
    {
        std::wstring Wide(const std::string& text)
        {
            if (text.empty()) { return {}; }
            const int count = MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0);
            std::wstring result(static_cast<std::size_t>(count), L'\0');
            if (count) { MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), result.data(), count); }
            return result;
        }

        void Fill(HDC dc, RECT area, COLORREF color)
        {
            HBRUSH brush = CreateSolidBrush(color);
            FillRect(dc, &area, brush);
            DeleteObject(brush);
        }
    }

    struct LoadingOverlay::Impl
    {
        HWND parent = nullptr, surface = nullptr;
        HFONT normal = nullptr, heading = nullptr;
        int dpi = 96;
        std::wstring project, scene;
        LoadingOverlayStatus status;

        int Scale(int value) const { return MulDiv(value, dpi, 96); }

        void Text(HDC dc, RECT area, const std::wstring& value, COLORREF color, bool title = false)
        {
            HGDIOBJ previous = SelectObject(dc, title ? heading : normal);
            SetTextColor(dc, color);
            DrawTextW(dc, value.c_str(), static_cast<int>(value.size()), &area,
                      DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
            SelectObject(dc, previous);
        }

        void Paint(HDC target, const RECT& client)
        {
            const int width = client.right, height = client.bottom;
            if (width <= 0 || height <= 0) { return; }
            HDC dc = CreateCompatibleDC(target);
            HBITMAP bitmap = CreateCompatibleBitmap(target, width, height);
            if (!dc || !bitmap) { if (dc) { DeleteDC(dc); } if (bitmap) { DeleteObject(bitmap); } return; }
            HGDIOBJ previous = SelectObject(dc, bitmap);
            SetBkMode(dc, TRANSPARENT);
            Fill(dc, client, RGB(21, 21, 21));
            const int cardWidth = std::min(Scale(620), width - Scale(32));
            const int cardHeight = std::min(Scale(284), height - Scale(32));
            RECT card{(width - cardWidth) / 2, (height - cardHeight) / 2,
                      (width + cardWidth) / 2, (height + cardHeight) / 2};
            Fill(dc, card, RGB(36, 36, 36));
            const int left = card.left + Scale(28), right = card.right - Scale(28);
            const int top = card.top + Scale(20);
            Text(dc, {left, top, right, top + Scale(24)}, L"OPENING SCENE", RGB(176, 178, 181));
            Text(dc, {left, top + Scale(30), right, top + Scale(62)}, project, RGB(233, 234, 235), true);
            Text(dc, {left, top + Scale(67), right, top + Scale(91)}, scene, RGB(176, 178, 181));
            Text(dc, {left, top + Scale(108), right, top + Scale(133)}, Wide(status.phase), RGB(233, 234, 235));
            Text(dc, {left, top + Scale(137), right, top + Scale(160)}, Wide(status.asset), RGB(176, 178, 181));
            RECT bar{left, top + Scale(179), right, top + Scale(183)};
            Fill(dc, bar, RGB(22, 22, 22));
            const int span = std::max(1, static_cast<int>(bar.right - bar.left)), segment = std::max(Scale(32), span / 5);
            const double cycle = std::fmod(status.elapsedSeconds * .4, 2.0);
            const double position = cycle <= 1.0 ? cycle : 2.0 - cycle;
            const int x = bar.left + static_cast<int>(position * (span - segment));
            Fill(dc, {x, bar.top, x + segment, bar.bottom}, RGB(105, 178, 241));
            char elapsed[96]{};
            std::snprintf(elapsed, sizeof(elapsed), "Elapsed %.1f s  |  This step %.1f s", status.elapsedSeconds, status.phaseSeconds);
            Text(dc, {left, top + Scale(198), right, top + Scale(220)}, Wide(elapsed), RGB(176, 178, 181));
            Text(dc, {left, top + Scale(223), right, top + Scale(246)}, Wide(status.counts), RGB(176, 178, 181));
            BitBlt(target, 0, 0, width, height, dc, 0, 0, SRCCOPY);
            SelectObject(dc, previous);
            DeleteObject(bitmap);
            DeleteDC(dc);
        }

        static LRESULT CALLBACK Procedure(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
        {
            if (message == WM_NCCREATE)
            {
                const CREATESTRUCTW* creation = reinterpret_cast<const CREATESTRUCTW*>(lparam);
                SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(creation->lpCreateParams));
            }
            Impl* self = reinterpret_cast<Impl*>(GetWindowLongPtrW(window, GWLP_USERDATA));
            if (message == WM_ERASEBKGND) { return 1; }
            if (self && message == WM_PAINT)
            {
                PAINTSTRUCT paint{};
                HDC dc = BeginPaint(window, &paint);
                RECT client{};
                GetClientRect(window, &client);
                self->Paint(dc, client);
                EndPaint(window, &paint);
                return 0;
            }
            return DefWindowProcW(window, message, wparam, lparam);
        }

        ~Impl()
        {
            if (surface) { DestroyWindow(surface); }
            if (normal) { DeleteObject(normal); }
            if (heading) { DeleteObject(heading); }
        }
    };

    LoadingOverlay::LoadingOverlay(Window& parent, const std::string& project, const std::string& scene)
        : impl(std::make_unique<Impl>())
    {
        impl->parent = reinterpret_cast<HWND>(parent.GetNativeHandle());
        impl->dpi = static_cast<int>(GetDpiForWindow(impl->parent));
        if (!impl->dpi) { impl->dpi = 96; }
        impl->project = Wide(project);
        impl->scene = Wide(scene);
        impl->normal = CreateFontW(-impl->Scale(14), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
        impl->heading = CreateFontW(-impl->Scale(21), 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
        WNDCLASSW type{};
        type.hInstance = GetModuleHandleW(nullptr);
        type.lpfnWndProc = &Impl::Procedure;
        type.lpszClassName = L"MikuEditor.LoadingOverlay";
        type.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        if (!RegisterClassW(&type) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
        { Log::Error("Cannot register the scene loading surface"); return; }
        impl->surface = CreateWindowExW(0, type.lpszClassName, L"", WS_CHILD | WS_VISIBLE,
            0, 0, static_cast<int>(parent.GetWidth()), static_cast<int>(parent.GetHeight()),
            impl->parent, nullptr, type.hInstance, impl.get());
        if (!impl->surface) { Log::Error("Cannot open the scene loading surface"); }
    }

    LoadingOverlay::~LoadingOverlay() = default;

    void LoadingOverlay::Update(const LoadingOverlayStatus& status)
    {
        if (!impl->surface) { return; }
        impl->status = status;
        RECT client{};
        GetClientRect(impl->parent, &client);
        SetWindowPos(impl->surface, HWND_TOP, 0, 0, client.right, client.bottom, SWP_NOACTIVATE);
        InvalidateRect(impl->surface, nullptr, FALSE);
        UpdateWindow(impl->surface);
    }
}
