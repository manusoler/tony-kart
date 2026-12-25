#include "egl.h"
#include "mando.h"
#include <filesystem>
using namespace prueba;

namespace {
void capture(int w, int h, const string& folder, int layout = 0, bool only = false) {
    std::filesystem::create_directories(folder);
    DisplayTest display(w, h, 4);
    Render renderer;
    Game g;
    g.init();
    Screen s;
    s.size(w, h, layout == 1 ? 86 : 0, layout == 1 ? 16 : 0, 0, layout == 1 ? 22 : 0);
    g.resize(s);
    assert(g.initGraphics(renderer));
    auto snap = [&](const string& name) {
        // El sombreador sin descartes solo ahorra trabajo: la imagen es la misma píxel a píxel.
        renderer.twoShaders = false;
        display.bind();
        g.frame(renderer);
        const auto single = display.pixels();
        renderer.twoShaders = true;
        display.bind();
        g.frame(renderer);
        if (single != display.pixels()) {
            fprintf(stderr, "%s: la imagen cambia con el sombreador sin descartes\n", name.c_str());
            exit(1);
        }
        display.capture((folder + "/" + name + ".png").c_str());
    };
    waitFor(g, 1.1f);
    snap("portada");
    tap(g, Act::Garage);
    snap("garaje");
    for (int id : {1, 2, 3, 4, 5, 6, 7}) {
        tap(g, Act::Choose, id);
        tap(g, Act::Model, (id == 7 ? 2 : id == 6 ? 5 : id) % 6);
        waitFor(g, .25f);
        if (!layout || id == 6 || id == 7)
            snap("piloto" + number(id));
    }
    tap(g, Act::Choose, 6);
    tap(g, Act::Model, 1);
    tap(g, Act::Paint, 7);
    snap("pintura");
    tap(g, Act::Back, 1);
    tap(g, Act::Options);
    snap("ajustes");
    if (only) {
        // Solo las pantallas que cambian con los mandos invertidos, con las dos aceleraciones.
        tap(g, Act::Mirror);
        assert(g.profile.mirror);
        snap("ajustes-zurdo");
        tap(g, Act::Mirror);
        tap(g, Act::Back);
        tap(g, Act::Play);
        tap(g, Act::PickMode, 0);
        tap(g, Act::Track, 0);
        tap(g, Act::Level, 0);
        tap(g, Act::Start);
        snap("tutorial");
        g.profile.mirror = true;
        g.layout();
        snap("tutorial-zurdo");
        g.profile.mirror = false;
        tap(g, Act::Skip);
        tap(g, Act::Grid);
        waitFor(g, 3.4f);
        // Hasta la primera caja, con un objeto en la ranura y un derrape cargando.
        runTo(g, 132, false);
        for (int manual = 0; manual < 2; manual++)
            for (int zurdo = 0; zurdo < 2; zurdo++) {
                g.profile.automatic = !manual;
                g.profile.mirror = zurdo;
                g.layout();
                finger(g, 0, 0, Act::Left);
                finger(g, 1, 0, Act::Drift);
                waitFor(g, .3f);
                snap(string(zurdo ? "zurdo" : "normal") + (manual ? "-gas" : ""));
                finger(g, 0, 1, Act::Left);
                finger(g, 1, 1, Act::Drift);
                waitFor(g, .2f);
            }
        return;
    }
    tap(g, Act::Back);
    tap(g, Act::Play);
    snap("modos");
    tap(g, Act::PickMode, 0);
    if (!layout) {
        for (int i = 0; i < 8; i++) {
            tap(g, Act::Track, i);
            waitFor(g, .7f);
            snap("pista" + number(i));
        }
    }
    tap(g, Act::Track, 0);
    snap("seleccion");
    tap(g, Act::Level, 0);
    tap(g, Act::Start);
    for (int i = 0; i < 3; i++) {
        snap("tutorial" + number(i));
        // La misma lección para quien llega con teclado o mando.
        g.keyFocus = true;
        g.focusDefault();
        g.layout();
        snap("teclas" + number(i));
        tap(g, Act::Next);
    }
    tap(g, Act::Grid);
    waitFor(g, .1f);
    snap("cuenta3");
    {
        // Con la cámara alta de la salida el recorte de primer plano no abre la calzada:
        // bajo el kart no puede verse el azul del mar.
        const auto image = display.pixels();
        int sea = 0;
        for (int y = int(h * .14f); y < int(h * .30f); y++)
            for (int x = int(w * .4f); x < int(w * .6f); x++) {
                const unsigned char* p = &image[4 * (size_t(y) * w + x)];
                sea += p[2] > 180 && p[2] > p[0] + 120;
            }
        assert(sea < 40);
    }
    waitFor(g, 2.3f);
    snap("salida");
    waitFor(g, 1);
    snap("adelante");
    runTo(g, 27, false);
    snap("carrera");
    runTo(g, 91, false);
    snap("objeto");
    tap(g, Act::Use);
    waitFor(g, .19f);
    snap("usar");
    // El derrape carga al entrar en la curva del auditorio, no en la recta anterior.
    runTo(g, 132, false);
    // Como quien ya ha girado a los dos lados: la carga es completa.
    g.race.k[0].sides = 3;
    finger(g, 0, 0, Act::Left);
    finger(g, 1, 0, Act::Drift);
    waitFor(g, .62f);
    assert(g.race.k[0].drift >= .46f);
    snap("derrape");
    finger(g, 0, 1, Act::Left);
    finger(g, 1, 1, Act::Drift);
    waitFor(g, .29f);
    snap("turbo");
    tap(g, Act::Pause);
    snap("pausa");
    tap(g, Act::Options);
    tap(g, Act::Automatic);
    snap("manual");
    tap(g, Act::Back);
    tap(g, Act::Resume);
    finger(g, 0, 0, Act::Gas);
    waitFor(g, 2);
    snap("gas");
    finger(g, 0, 1, Act::Gas);
    g.pause();
    tap(g, Act::Options);
    tap(g, Act::Automatic);
    tap(g, Act::Back);
    tap(g, Act::Resume);
    runTo(g, 786);
    snap("rampa");
    runTo(g, 835);
    snap("salto");
    reachFinish(g);
    waitFor(g, .731f);
    snap("resultado");
    tap(g, Act::Menu);
    tap(g, Act::Play);
    tap(g, Act::PickMode, int(Mode::Cup));
    tap(g, Act::Cup, 1);
    snap("copas");
    tap(g, Act::Start);
    tap(g, Act::Grid);
    reachFinish(g);
    tap(g, Act::Menu);
    tap(g, Act::Play);
    tap(g, Act::PickMode, int(Mode::Cup));
    snap("continuar");
    tap(g, Act::ResumeCup);
    for (int i = 1; i < 4; i++) {
        if (i == 3) {
            // La guía enseña una copa ganada. Antes de la última prueba el jugador lleva tres
            // victorias y ningún rival puede alcanzarlo, llegue como llegue.
            auto& c = g.profile.cup[1];
            const int rest[] = {30, 26, 22, 18, 14, 11, 8};
            for (int id = 0, n = 0; id < pilots; id++)
                c.scores[id] = id == c.entrant.driver ? 45 : rest[n++];
        }
        tap(g, Act::Grid);
        reachFinish(g);
        waitFor(g, .53f);
        snap("prueba" + number(i + 1));
        tap(g, Act::Places);
        snap("puntos" + number(i + 1));
        tap(g, Act::NextRound);
    }
    tap(g, Act::Garage);
    tap(g, Act::Choose, 7);
    tap(g, Act::Model, 2);
    assert(g.profile.unlocked(6));
    tap(g, Act::Paint, 6);
    snap("oro");
    tap(g, Act::Back);
    tap(g, Act::Play);
    tap(g, Act::PickMode, int(Mode::Clock));
    tap(g, Act::Track, 1);
    tap(g, Act::Start);
    tap(g, Act::Grid);
    reachFinish(g);
    snap("record");
    tap(g, Act::Replay);
    finger(g, 1, 0, Act::Brake);
    waitFor(g, 3.713f);
    finger(g, 1, 1, Act::Brake);
    runTo(g, 13);
    snap("fantasma");
    runTo(g, 95);
    snap("fantasma2");
    g.pause();
    tap(g, Act::Retire);
    tap(g, Act::Confirm);
    // La salida lleva a los circuitos: dos pasos atrás hasta la portada.
    tap(g, Act::Back);
    tap(g, Act::Back);
    tap(g, Act::Records);
    snap("trofeos");
    if (layout)
        return;
    tap(g, Act::Back);
    tap(g, Act::Play);
    tap(g, Act::PickMode, int(Mode::Quick));
    constexpr int places[8][5] = {{28, 92, 155, 431, 976},   {10, 80, 240, 481, 754}, {35, 98, 321, 710, 914},
                                  {19, 72, 168, 454, 944},   {30, 78, 492, 557, 632}, {16, 62, 185, 450, 654},
                                  {30, 118, 374, 507, 1090}, {12, 120, 240, 561, 735}};
    for (int i = 0; i < 8; i++) {
        tap(g, Act::Garage);
        tap(g, Act::Choose, i);
        tap(g, Act::Model, i % 6);
        tap(g, Act::Paint, 0);
        tap(g, Act::Back);
        tap(g, Act::Track, i);
        tap(g, Act::Start);
        for (int j = 0; j < 3; j++) {
            waitFor(g, j ? 1.39f : .46f);
            snap("viaje" + number(i) + "-" + number(j));
        }
        tap(g, Act::Grid);
        for (int j = 0; j < 5; j++) {
            runTo(g, places[i][j]);
            snap("barrio" + number(i) + "-" + number(j));
        }
        g.pause();
        tap(g, Act::Retire);
        tap(g, Act::Confirm);
    }
}
} // namespace
int main(int argc, char** argv) {
    string mode = argc > 1 ? argv[1] : "principal";
    if (mode == "zurdo") {
        // Los mandos invertidos en los tres formatos, en su propia carpeta.
        capture(1280, 720, "build/zurdo/principal", 0, true);
        capture(1560, 720, "build/zurdo/ancha", 1, true);
        capture(1024, 768, "build/zurdo/tableta", 2, true);
    } else if (mode == "ancha")
        capture(1560, 720, "build/ancha", 1);
    else if (mode == "tableta")
        capture(1024, 768, "build/tableta", 2);
    else
        capture(1280, 720, "build/capturas");
}
