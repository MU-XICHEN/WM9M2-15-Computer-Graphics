#include "window/Window.h"
#include "base/Core.h"
#include <Windows.h>

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nShowCmd)
{
    Window window;
    window.create(1024, 1024, "My Window");

    Core core;
    core.init(window.hwnd(), window.width(), window.height());

    // Main loop
    while (true)
    {
        core.beginFrame();

        if (!window.processMessages())
            break;

        core.finishFrame();
    }
    core.flushGraphicsQueue();
    return 0;
}
