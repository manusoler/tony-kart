#include "vista.h"
#include "egl.h"
using namespace kart;
int main(int argc, char** argv) {
    int w = 1840, h = 680;
    int start = argc > 1 ? atoi(argv[1]) : 0;
    bool back = argc > 2;
    DisplayTest context(w, h, 4);
    Scene stage;
    stage.piece().ground({}, 100, 100, 0xacc7de, Baldosa);
    Render renderer;
    if (!renderer.init(stage))
        return 1;
    Screen screen;
    screen.size(w, h);
    Mesh m, shadows;
    for (int i = 0; i < 4; i++) {
        int id = i + start;
        m.pose = Pose{{(i - 1.5f) * 3.42f, 0, 0}}.yaw((back ? 0 : PI) - .399f);
        Motion motion;
        motion.time = 1.49f;
        vehicle(m, id, id % 6, 0, motion);
        shadows.pose = m.pose;
        shadows.ground({0, .01f, 0}, 2.63f, 3.54f, 0x172039, Sombra);
    }
    Camera c;
    c.p = {0, 4.7f, 15.2f};
    c.aim = {0, 1.21f, 0};
    c.fov = 20;
    context.bind();
    renderer.frame(c, screen, m, shadows, {}, 0);
    context.capture(("build/modelos" + number(start) + (back ? "-atras" : "") + ".png").c_str());
}
