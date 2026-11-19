#include "GamesEngineeringBase.h"
#include "Screen.h"
#include "practices/RenderGEM.h"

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

    constexpr auto model = GE::practices::GEMModel::Bunny;
    const auto vertexList = GE::practices::loadGEMVertices(model);

    while (true)
    {
        const float dt = timer.dt();
        // Check whether window is alive.
        if (canvas.checkCloseRequested())
            break;

        canvas.clear();

        // draw something.
        if (model == GE::practices::GEMModel::Cube)
            GE::practices::renderGEMCube(canvas, screen, dt, vertexList);
        else
            GE::practices::renderGEMBunny(canvas, screen, dt, vertexList);

        // Events like mouse/keyboard are saved in present() by pumpLoop().
        canvas.present();
    }

    return 0;
}
