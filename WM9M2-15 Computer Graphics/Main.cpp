#include <Windows.h>
#include "window/Window.h"
#include "pipeline/Core.h"
#include "temp/temp.h"

int WINAPI
WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nShowCmd)
{
    Window window;
    window.create(800, 600, "My Window");

    Core core;
    core.init(window.hwnd(), window.width(), window.height());

    DrawHolder dh;
    dh.init(&core, "C:\\dev\\Container-WM9M2-ComputerGraphics\\WM9M2-15-Computer-Graphics\\WM9M2-15 Computer Graphics\\resources\\shaders\\shaders.txt");

    while (true)
    {

        // record other rendering commands here.
        if (!window.processMessages())
            break;

        // wait for previous commands to complete, and
        // reset command lists for the new frame.
        core.beginFrame();

        dh.draw(&core);

        // run the command list and present the frame.
        core.finishFrame();
    }
    return 0;
}
