#include "Core/Window.h"
#include "Graphics/D3D12Context.h"

#include <Windows.h>

#include <exception>

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int)
{
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

    try
    {
        wn::Window window(instance, L"WNEgine - DirectX 12", 1280, 720);
        wn::D3D12Context graphics;
        graphics.Initialize(window.NativeHandle(), window.ClientWidth(), window.ClientHeight());

        while (window.ProcessMessages())
        {
            if (window.IsMinimized())
            {
                WaitMessage();
                continue;
            }

            graphics.Resize(window.ClientWidth(), window.ClientHeight());
            graphics.Render();
        }

        graphics.WaitForGpu();
        return 0;
    }
    catch (const std::exception& error)
    {
        MessageBoxA(nullptr, error.what(), "WNEgine fatal error", MB_OK | MB_ICONERROR);
        return 1;
    }
}
