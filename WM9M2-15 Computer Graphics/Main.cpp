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

    std::vector<GEMLoader::GEMMesh> meshes;
    std::vector<Vec4> vertexList;
    GE::practices::loadGEMVertices(meshes, vertexList);

    while (true)
    {
        const float dt = timer.dt();
        // Check whether window is alive.
        if (canvas.checkCloseRequested())
            break;

        canvas.clear();

        // draw something.
        GE::practices::renderGEMVertices(canvas, screen, dt, meshes, vertexList);

        // Events like mouse/keyboard are saved in present() by pumpLoop().
        canvas.present();
    }

    return 0;
}
