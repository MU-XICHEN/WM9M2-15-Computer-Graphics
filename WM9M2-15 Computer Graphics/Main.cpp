#include "window/Window.h"
#include "base/Core.h"
#include <Windows.h>

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nShowCmd)
{
    Window window;
    window.create(800, 600, "My Window");

    Core core;
    core.init(window.hwnd(), window.width(), window.height());

    // Main loop
    while (true)
    {
        // wait for previous commands to complete, and
        // reset command lists for the new frame.
        core.beginFrame();

        // record other rendering commands here.
        if (!window.processMessages())
            break;

        // run the command list and present the frame.
        core.finishFrame();
    }
    return 0;
}
