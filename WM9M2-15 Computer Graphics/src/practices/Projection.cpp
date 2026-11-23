#include "practices/Projection.h"
#include <GEHeader/GE_Math.h>
#include "base/Screen.h"
#include "base/GamesEngineeringBase.h"

namespace GE::practices
{
    void drawProjectiveTriangle(GamesEngineeringBase::Window &canvas,
                                const Screen &screen)
    {
        Triangle<Vec4> tri;
        tri.v0 = Vec4(0.0f, 0.3f, 1.0f, 1.0f);
        tri.v1 = Vec4(0.3f, -0.3f, 1.0f, 1.0f);
        tri.v2 = Vec4(-0.3f, -0.3f, 1.0f, 1.0f);

        Matrix projection = Matrix::createProjectiveMatrix(
            std::numbers::pi_v<float> / 4.0f,                                     // 45 degrees in radians
            static_cast<float>(screen.width) / static_cast<float>(screen.height), // aspect ratio
            0.1f,                                                                 // near plane
            1.0f                                                                  // far plane
        );

        // apply projection matrix to triangle vertices
        tri.v0 = projection.mul(tri.v0);
        tri.v1 = projection.mul(tri.v1);
        tri.v2 = projection.mul(tri.v2);

        // divide by w and transform to screen space
        tri.v0 = screen.ndcToScreen(tri.v0.project());
        tri.v1 = screen.ndcToScreen(tri.v1.project());
        tri.v2 = screen.ndcToScreen(tri.v2.project());

        Vec4 tr, bl;
        screen.findBounds(tri.v0, tri.v1, tri.v2, tr, bl);

        for (int y = static_cast<int>(bl.y); y <= static_cast<int>(tr.y); ++y)
        {
            for (int x = static_cast<int>(bl.x); x <= static_cast<int>(tr.x); ++x)
            {
                Vec4 p = {static_cast<float>(x), static_cast<float>(y), 0.0f, 0.0f};
                Vec4 bary = tri.barycentrics(p);
                if (bary.x >= 0 && bary.y >= 0 && bary.z >= 0)
                {
                    // interpolate color.
                    canvas.draw(x, y, bary.x * 255, bary.y * 255, bary.z * 255);
                }
            }
        }
    }
}
