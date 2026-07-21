#pragma once

#include <Windows.h>

#include <cstdint>

namespace wn
{
class Window final
{
public:
    Window(HINSTANCE instance, const wchar_t* title, std::uint32_t clientWidth, std::uint32_t clientHeight);
    ~Window();

    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    [[nodiscard]] bool ProcessMessages() const;
    [[nodiscard]] HWND NativeHandle() const noexcept { return handle_; }
    [[nodiscard]] std::uint32_t ClientWidth() const noexcept;
    [[nodiscard]] std::uint32_t ClientHeight() const noexcept;
    [[nodiscard]] bool IsMinimized() const noexcept { return IsIconic(handle_) != FALSE; }

private:
    static LRESULT CALLBACK WindowProcedure(HWND handle, UINT message, WPARAM wParam, LPARAM lParam);
    LRESULT HandleMessage(UINT message, WPARAM wParam, LPARAM lParam);

    static constexpr const wchar_t* ClassName = L"WNEgineWindowClass";

    HINSTANCE instance_ = nullptr;
    HWND handle_ = nullptr;
};
} // namespace wn
