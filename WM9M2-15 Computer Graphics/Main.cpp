#include <Windows.h>
#include "window/Window.h"
#include "pipeline/Pipeline.h"
#include "pipeline/ShaderManager.h"
#include "pipeline/PSOManager.h"
#include "temp/temp.h"

Pipeline g_pipeline;
ShaderManager g_shader_manager;
PSOManager g_pso_manager;

void startUpInstances();
void shutDownInstances();

int WINAPI
WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nShowCmd)
{
    Window window;
    window.create(800, 600, "My Window");

    startUpInstances();

    {
        g_pipeline.init(window.hwnd(), window.width(), window.height());

        DrawHolder dh;
        if (!dh.init())
        {
            shutDownInstances();
            return 1;
        }

        while (true)
        {

            // record other rendering commands here.
            if (!window.processMessages())
                break;

            // wait for previous commands to complete, and
            // reset command lists for the new frame.
            g_pipeline.beginFrame();

            dh.draw();

            // run the command list and present the frame.
            g_pipeline.finishFrame();
        }

        // make sure all GPU work is finished before shutting down.
        g_pipeline.flushGraphicsQueue();
    }

    shutDownInstances();
    return 0;
}

void startUpInstances()
{
    g_pipeline.startUp();
    g_shader_manager.startUp();
    g_pso_manager.startUp();
}

void shutDownInstances()
{
    g_pso_manager.shutDown();
    g_shader_manager.shutDown();
    g_pipeline.shutDown();
}
