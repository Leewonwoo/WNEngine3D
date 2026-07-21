#include "Core/Window.h"

#include <stdexcept>

namespace wn
{
Window::Window(HINSTANCE instance, const wchar_t* title, std::uint32_t clientWidth, std::uint32_t clientHeight)
    : instance_(instance)
{
    WNDCLASSEXW windowClass{};
    windowClass.cbSize = sizeof(windowClass);
    windowClass.style = CS_HREDRAW | CS_VREDRAW;
    windowClass.lpfnWndProc = WindowProcedure;
    windowClass.hInstance = instance_;
    windowClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    windowClass.hbrBackground = static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
    windowClass.lpszClassName = ClassName;

    if (RegisterClassExW(&windowClass) == 0)
    {
        throw std::runtime_error("Failed to register the window class.");
    }

    RECT windowRectangle{0, 0, static_cast<LONG>(clientWidth), static_cast<LONG>(clientHeight)};
    constexpr DWORD windowStyle = WS_OVERLAPPEDWINDOW;
    if (AdjustWindowRectEx(&windowRectangle, windowStyle, FALSE, 0) == FALSE)
    {
        UnregisterClassW(ClassName, instance_);
        throw std::runtime_error("Failed to calculate the window size.");
    }

    handle_ = CreateWindowExW(
        0,
        ClassName,
        title,
        windowStyle,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        windowRectangle.right - windowRectangle.left,
        windowRectangle.bottom - windowRectangle.top,
        nullptr,
        nullptr,
        instance_,
        this);

    if (handle_ == nullptr)
    {
        UnregisterClassW(ClassName, instance_);
        throw std::runtime_error("Failed to create the application window.");
    }

    ShowWindow(handle_, SW_SHOWDEFAULT);
    UpdateWindow(handle_);
}

Window::~Window()
{
    if (handle_ != nullptr && IsWindow(handle_) != FALSE)
    {
        DestroyWindow(handle_);
    }
    UnregisterClassW(ClassName, instance_);
}

bool Window::ProcessMessages() const
{
    MSG message{};
    while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE) != FALSE)
    {
        if (message.message == WM_QUIT)
        {
            return false;
        }

        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    return true;
}

std::uint32_t Window::ClientWidth() const noexcept
{
    RECT rectangle{};
    GetClientRect(handle_, &rectangle);
    return static_cast<std::uint32_t>(rectangle.right - rectangle.left);
}

std::uint32_t Window::ClientHeight() const noexcept
{
    RECT rectangle{};
    GetClientRect(handle_, &rectangle);
    return static_cast<std::uint32_t>(rectangle.bottom - rectangle.top);
}

LRESULT CALLBACK Window::WindowProcedure(HWND handle, UINT message, WPARAM wParam, LPARAM lParam)
{
    Window* window = nullptr;

    if (message == WM_NCCREATE)
    {
        const auto* createData = reinterpret_cast<CREATESTRUCTW*>(lParam);
        window = static_cast<Window*>(createData->lpCreateParams);
        SetWindowLongPtrW(handle, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(window));
        window->handle_ = handle;
    }
    else
    {
        window = reinterpret_cast<Window*>(GetWindowLongPtrW(handle, GWLP_USERDATA));
    }

    return window != nullptr ? window->HandleMessage(message, wParam, lParam)
                             : DefWindowProcW(handle, message, wParam, lParam);
}

LRESULT Window::HandleMessage(UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_CLOSE:
        DestroyWindow(handle_);
        return 0;
    case WM_DESTROY:
        handle_ = nullptr;
        PostQuitMessage(0);
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_GETMINMAXINFO:
    {
        auto* minimumSize = reinterpret_cast<MINMAXINFO*>(lParam);
        minimumSize->ptMinTrackSize.x = 640;
        minimumSize->ptMinTrackSize.y = 360;
        return 0;
    }
    default:
        return DefWindowProcW(handle_, message, wParam, lParam);
    }
}
} // namespace wn
