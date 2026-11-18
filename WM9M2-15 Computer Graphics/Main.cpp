#include "GamesEngineeringBase.h"
#include "Math/Math.h"
#include <cmath>
using namespace std;

const int width = 800;
const int height = 600;
const float pi = 3.14159265f;
bool running = true;

void findBounds(const Vec4 &v0, const Vec4 &v1, const Vec4 &v2, Vec4 &tr, Vec4 &bl)
{
    tr.x = min(max(max(v0.x, v1.x), v2.x), static_cast<float>(width - 1));
    tr.y = min(max(max(v0.y, v1.y), v2.y), static_cast<float>(height - 1));
    bl.x = max(min(min(v0.x, v1.x), v2.x), static_cast<float>(0));
    bl.y = max(min(min(v0.y, v1.y), v2.y), static_cast<float>(0));
}

void drawProjection(GamesEngineeringBase::Window &canvas,
                    const Screen &screen)
{
    Triangle tri;
    tri.v0 = Vec4(0, 0.3, 1, 1);
    tri.v1 = Vec4(0.3, -0.3, 1, 1);
    tri.v2 = Vec4(-0.3, -0.3, 1, 1);

    Matrix projection = Matrix::createProjectiveMatrix(
        45.0f * pi / 180.0f,                                    // fovY in radians
        static_cast<float>(width) / static_cast<float>(height), // aspect ratio
        0.1f,                                                   // near plane
        1.0f                                                   // far plane
    );

    // apply projection matrix to triangle vertices
    tri.v0 = projection.mul(tri.v0);
    tri.v1 = projection.mul(tri.v1);
    tri.v2 = projection.mul(tri.v2);

    // divide by w and transform to screen space
    tri.v0 = screen.transformVertexToScreen(tri.v0.project());
    tri.v1 = screen.transformVertexToScreen(tri.v1.project());
    tri.v2 = screen.transformVertexToScreen(tri.v2.project());

    Vec4 tr, bl;
    findBounds(tri.v0, tri.v1, tri.v2, tr, bl);

    for (int y = static_cast<int>(bl.y); y <= static_cast<int>(tr.y); ++y)
    {
        for (int x = static_cast<int>(bl.x); x <= static_cast<int>(tr.x); ++x)
        {
            Vec4 p = {static_cast<float>(x), static_cast<float>(y), 0.0f, 0.0f};
            Vec4 bary = tri.computeBarycentricCoordinates(p);
            if (bary.x >= 0 && bary.y >= 0 && bary.z >= 0)
            {
                // interpolate color.
                canvas.draw(x, y, bary.x * 255, bary.y * 255, bary.z * 255);
            }
        }
    }
}

int main()
{

    GamesEngineeringBase::Window canvas;
    Screen screen(width, height);

    // initialize canvas
    canvas.create(static_cast<unsigned int>(screen.width),
                  static_cast<unsigned int>(screen.height), "Tiles");

    while (running)
    {
        // Check whether window is alive.
        if (canvas.keyPressed(VK_ESCAPE) || canvas.checkCloseRequested())
            running = false;

        canvas.clear();

        // draw
        drawProjection(canvas, screen);

        // Events like mouse/keyboard are saved in present() by pumpLoop().
        canvas.present();
    }

    return 0;
}
