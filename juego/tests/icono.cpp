#include "vista.h"
#include "egl.h"
using namespace kart;
int main(int argc, char**) {
    const bool adaptive = argc > 1;
    int side = adaptive ? 432 : 192;
    DisplayTest display(side, side, 4);
    Scene stage;
    auto& space = stage.piece();
    space.ground({0, -.076f, 0}, 76, 36, 0x106099);
    space.rod({0, 1.53f, -3.146f}, {0, 1.53f, -3.025f}, 2.693f, 2.693f, 0xffd12f, 32, Luz);
    for (int j = -7; j <= 7; j++)
        for (int k = 0; k < 2; k++)
            space.face({j * .584f, -.062f + .584f * k, -2.974f}, .585f, .585f, (j + k) % 2 ? 0x152947 : white,
                       Luz);
    Render renderer;
    if (!renderer.init(stage))
        return 1;
    Mesh m, sh;
    m.pose = sh.pose = Pose{}.yaw(PI + .594f);
    Motion action;
    action.time = 1.48f;
    action.turn = -.286f;
    vehicle(m, 0, 0, 0, action);
    sh.ground({}, 2.798f, 3.83f, 0x091b32, Sombra);
    Camera c;
    c.p = {0, 2.453f, 6.18f};
    c.aim = {0, 1.18f, 0};
    c.fov = adaptive ? 47.2f : 34.1f;
    Screen screen;
    screen.size(side, side);
    display.bind();
    renderer.frame(c, screen, m, sh, {}, .6f);
    display.capture(adaptive ? "juego/android/res/drawable-nodpi/icono.png"
                             : "juego/android/res/mipmap-xxxhdpi/coche.png");
}
