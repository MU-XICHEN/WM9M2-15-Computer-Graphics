#include "base/GamesEngineeringBase.h"
#include "base/Screen.h"
#include "render/RenderCore.h"

using namespace std;

int main()
{

    // initialize canvas
    GamesEngineeringBase::Window canvas;
    Screen screen(800, 600);
    canvas.create(static_cast<unsigned int>(screen.width),
                  static_cast<unsigned int>(screen.height), "Tiles");

    // initialize timer
    GamesEngineeringBase::Timer timer;
    timer.reset();

    constexpr auto model = GE::GEMModel::Bunny;
    const auto modelVertices = GE::loadGEMVertices(model);

    while (true)
    {
        const float dt = timer.dt();
        // Check whether window is alive.
        if (canvas.checkCloseRequested())
            break;

        canvas.clear();

        GE::renderGEMCore(canvas, screen, dt, modelVertices);

        // Events like mouse/keyboard are saved in present() by pumpLoop().
        canvas.present();
    }

    return 0;
}
