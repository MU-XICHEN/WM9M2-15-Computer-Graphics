#include <Windows.h>
#include "base/Timer.h"
#include "window/Window.h"
#include "pipeline/Pipeline.h"
#include "pipeline/ShaderManager.h"
#include "pipeline/PSOManager.h"
#include "texture/TextureManager.h"
#include "GameScene.h"

namespace Alder
{
    Window g_window;
    Pipeline g_pipeline;
    ShaderManager g_shader_manager;
    PSOManager g_pso_manager;
    TextureManager g_texture_manager;
}

namespace
{
    /**
     * shared services allocate resources in startUp() and release them in shutDown().
     */
    void startUpInstances();
    void gameLoop(GameScene &scene);
    void shutDownInstances();
}

// <-- WinMain -->

int WINAPI
WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nShowCmd)
{

    startUpInstances();

    Alder::g_window.create(1024, 768, "Solar System");

    Alder::g_pipeline.init(Alder::g_window.hwnd(), Alder::g_window.width(), Alder::g_window.height());

    int exitCode = EXIT_FAILURE;

    // destroy the scene before shutting down the shared services.
    {
        GameScene scene;
        if (scene.init(Alder::g_window.width(), Alder::g_window.height()))
        {
            gameLoop(scene);
            exitCode = EXIT_SUCCESS;
        }
    }
    shutDownInstances();

    return exitCode;
}

// <-- Helper Functions -->
namespace
{
    void gameLoop(GameScene &scene)
    {
        Alder::Timer timer;
        while (Alder::g_window.processMessages())
        {
            // update dt
            timer.tick();
            const float dt = timer.dt();

            // update scene
            scene.update(dt, timer.totalTime());
            Alder::g_pipeline.beginFrame();

            // draw
            scene.draw();

            // present frame
            Alder::g_pipeline.finishFrame();
        }

        Alder::g_pipeline.flushGraphicsQueue();
    }

    void startUpInstances()
    {
        Alder::g_window.startUp();
        Alder::g_pipeline.startUp();
        Alder::g_shader_manager.startUp();
        Alder::g_pso_manager.startUp();
        Alder::g_texture_manager.startUp();
    }

    void shutDownInstances()
    {
        Alder::g_texture_manager.shutDown();
        Alder::g_pso_manager.shutDown();
        Alder::g_shader_manager.shutDown();
        Alder::g_pipeline.shutDown();
        Alder::g_window.shutDown();
    }
}
