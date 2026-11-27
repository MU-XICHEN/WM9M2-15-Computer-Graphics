#include <Windows.h>
#include <chrono>
#include "window/Window.h"
#include "pipeline/Pipeline.h"
#include "pipeline/ShaderManager.h"
#include "pipeline/PSOManager.h"
#include "temp/temp.h"

Pipeline g_pipeline;
ShaderManager g_shader_manager;
PSOManager g_pso_manager;

namespace
{
    using namespace std::chrono;

    void startUpInstances();
    void shutDownInstances();
    void updateTimeInfo(steady_clock::time_point &previousFrameTime, float &dt);
}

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

        auto currentTime = steady_clock::now();
        float dt = 0.0f;
        while (true)
        {
            updateTimeInfo(currentTime, dt);

            // record other rendering commands here.
            if (!window.processMessages())
                break;

            // wait for previous commands to complete, and
            // reset command lists for the new frame.
            g_pipeline.beginFrame();

            dh.draw(dt, window.width(), window.height());

            // run the command list and present the frame.
            g_pipeline.finishFrame();
        }

        // make sure all GPU work is finished before shutting down.
        g_pipeline.flushGraphicsQueue();
    }

    shutDownInstances();
    return 0;
}

namespace
{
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

    // current frame time
    void updateTimeInfo(steady_clock::time_point &previousFrameTime, float &dt)
    {
        const auto currentFrameTime = steady_clock::now();
        dt = duration<float>(currentFrameTime - previousFrameTime).count();
        previousFrameTime = currentFrameTime;
    }

}