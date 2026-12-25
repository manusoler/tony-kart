// Las láminas de la guía utilizan los mismos modelos, colores, iconos y coordenadas del juego.
#include "interfaz.h"
#include "egl.h"
#include <cassert>
#include <filesystem>
#include <fstream>
using namespace kart;
const string out = "build/capturas/";
namespace {
void lineup() {
    DisplayTest d(1600, 900);
    Game g;
    g.init();
    Render renderer;
    assert(g.initGraphics(renderer));
    Screen s;
    s.size(1600, 900);
    auto road = g.home.get(53);
    struct Pilot {
        int id, car;
        float x, y, angle;
    };
    constexpr Pilot cast[] = {{5, 5, -6.15f, -6.64f, .24f}, {1, 0, -1.91f, -7.42f, .12f},
                              {3, 3, 2.16f, -7.25f, -.21f}, {4, 4, 6.1f, -6.84f, -.25f},
                              {2, 2, -3.44f, -3.16f, .33f}, {6, 1, 3.67f, -2.75f, -.412f},
                              {7, 2, .246f, -3.25f, -.28f}, {0, 0, -.711f, .45f, .37f}};
    auto draw = [&](int angle) {
        g.mobile.clear();
        g.shadows.clear();
        for (auto p : cast) {
            Motion state;
            state.time = 1.94f + p.id * .28f;
            state.cheer = p.id == 3 || p.id == 0 ? 0 : .851f;
            state.turn = -p.angle;
            auto at = road.frame().moved({p.x, 0, p.y}).yaw(PI + p.angle);
            g.mobile.pose = at;
            vehicle(g.mobile, p.id, p.car, 0, state);
            g.shadows.pose = at;
            g.shadows.ground({0, .057f, 0}, 2.91f, 3.8f, 0x151f34, Sombra);
        }
        attractions(g.mobile, g.home, 1.01f, g.camera.p);
        Camera cam;
        auto frame = road.frame();
        cam.p = frame(angle ? V3{-1.1f, 4.36f, 8.679f} : V3{.18f, 4.81f, 8.66f});
        cam.aim = frame({0, 1.24f, -2.17f});
        cam.fov = angle ? 36.1f : 34.77f;
        d.bind();
        renderer.frame(cam, s, g.mobile, g.shadows, {}, 1.21f);
        d.capture((out + (angle ? "grupo" : "parrilla") + ".png").c_str());
    };
    draw(0);
    draw(1);
}
void icons() {
    DisplayTest d(192, 192, 4);
    Render renderer;
    Game g;
    g.init();
    Scene scene;
    assert(renderer.init(scene));
    auto& screen = g.screen;
    screen.w = screen.h = screen.R = screen.B = 192;
    screen.width = screen.height = 192;
    Camera cam;
    cam.p = {0, 1.24f, 6};
    for (int id = 0; id < 14; id++) {
        g.ui.points.clear();
        hud::Paint a(g);
        a.rect(96, 96, 192, 192, 0x102545);
        if (id >= 6) {
            a.portrait(id - 6, 96, 96, 188);
        } else {
            a.arc(96, 96, 87, 7, 0, TAU, itemColors[id + 1], 255, 64);
            a.badge(Item(1 + id), 96, 96, 62);
        }
        d.bind();
        renderer.frame(cam, screen, {}, {}, g.ui, 0);
        string name = id >= 6 ? "cara" + number(id - 6) : "objeto" + number(id + 1);
        d.capture((out + name + ".png").c_str());
    }
}
void maps() {
    std::ofstream data(out + "pistas.csv");
    data << "pista,nombre,metro,lateral,ancho,x,z,tipo\n";
    for (int i = 0; i < 8; i++) {
        Track t;
        t.create(i);
        auto mark = [&](float at, float d, const string& name) {
            V3 pt = t.get(at).pos(d);
            data << i << "," << routes[i].name << "," << at << "," << d << "," << t.half << "," << pt.x << ","
                 << pt.z << "," << name << "\n";
        };
        for (int j = 0; j < t.length; j += 5)
            mark(j, 0, "eje");
        for (auto a : t.pads)
            mark(a.s, a.d, "turbo");
        for (auto f : t.jumps)
            mark(f.s, f.d, "salto");
        mark(t.shortcut.center - shortcutSign, t.shortcut.side, "señal");
        mark(t.length, 0, "meta");
    }
}
} // namespace
int main() {
    std::filesystem::create_directories(out);
    maps();
    icons();
    lineup();
}
