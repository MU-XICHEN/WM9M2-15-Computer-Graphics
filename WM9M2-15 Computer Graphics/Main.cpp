#include "GamesEngineeringBase.h"
#include "Screen.h"

using namespace std;

int main()
{

    GamesEngineeringBase::Window canvas;
    Screen screen(800, 600);

    // initialize canvas
    canvas.create(static_cast<unsigned int>(screen.width),
                  static_cast<unsigned int>(screen.height), "Tiles");

    while (true)
    {
        // Check whether window is alive.
        if (canvas.checkCloseRequested())
            break;

        canvas.clear();

        // draw something.

        // Events like mouse/keyboard are saved in present() by pumpLoop().
        canvas.present();
    }

    return 0;
}
