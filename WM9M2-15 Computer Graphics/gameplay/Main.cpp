#include <Windows.h>
#include <chrono>
#include "window/Window.h"
#include "pipeline/Pipeline.h"
#include "pipeline/ShaderManager.h"
#include "pipeline/PSOManager.h"
#include "texture/TextureManager.h"
#include "GameScene.h"

Pipeline g_pipeline;
ShaderManager g_shader_manager;
PSOManager g_pso_manager;
TextureManager g_texture_manager;

namespace
{
    /**
     * Prevent mutual dependencies between instances through the singleton pattern.
     *
     * Ensure that the initialization of the singleton does not carry resource initialization.
     *
     * Resource initialization is uniformly placed in `startUp()`, and destruction is placed in `shutDown()`.
     */
    void startUpInstances();
    void gameLoop(const Window &window, const GameScene &scene);
    void shutDownInstances();
}

// <-- WinMain -->

int WINAPI
WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nShowCmd)
{

    startUpInstances();

    Window window;
    window.create(1024, 768, "Rhythm Game");

    g_pipeline.init(window.hwnd(), window.width(), window.height());

    int exitCode = EXIT_FAILURE;

    // use a scoped block to ensure GameScene destructs before shutting down instances.
    {
        GameScene scene;
        if (scene.init(window.width(), window.height()))
        {
            gameLoop(window, scene);
            exitCode = EXIT_SUCCESS;
        }
    }
    shutDownInstances();

    return exitCode;
}

// <-- Helper Functions -->
namespace
{
    using namespace std::chrono;

    void gameLoop(const Window &window, const GameScene &scene)
    {
        while (window.processMessages())
        {
            g_pipeline.beginFrame();
            scene.draw();
            g_pipeline.finishFrame();
        }

        g_pipeline.flushGraphicsQueue();
    }

    void startUpInstances()
    {
        g_pipeline.startUp();
        g_shader_manager.startUp();
        g_pso_manager.startUp();
        g_texture_manager.startUp();
    }

    void shutDownInstances()
    {
        g_texture_manager.shutDown();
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
