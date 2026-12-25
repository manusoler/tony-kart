#pragma once
#include "juego.h"
#include <cassert>
#include <cstdio>

namespace prueba {
using namespace kart;
constexpr float tick = 1.f / 120;

inline V center(const Game& g, Act a, int val = 0) {
    auto b = g.find(a, val);
    if (!b) {
        fprintf(stderr, "Falta el botón %d, variante %d, en pantalla %d\n", int(a), val, int(g.page));
        abort();
    }
    return b->pos;
}
inline void finger(Game& g, int id, int state, Act a, int arg = 0) {
    auto p = center(g, a, arg);
    g.touchPx(state, id, p.x * g.screen.px, p.z * g.screen.px);
}
inline void tap(Game& g, Act a, int arg = 0) {
    g.still = 0;
    finger(g, 9, 0, a, arg);
    finger(g, 9, 1, a, arg);
}
inline void waitFor(Game& g, float seconds) {
    for (int j = 0, n = int(roundf(seconds * 60)); j < n; ++j)
        g.step(1.f / 60);
}
inline void runTo(Game& g, float distance, bool use = true) {
    assert(g.page == Page::Running);
    for (int j = 0; j < 230 * 30 && g.page == Page::Running && g.race.k[0].s < distance; j++) {
        const auto& r = g.race.k[0];
        if (use && r.item && !r.take && !r.spin)
            tap(g, Act::Use);
        g.step(1.f / 30);
    }
    assert(g.page == Page::Finish || g.race.k[0].s >= distance);
}
inline void reachFinish(Game& g, bool use = true) {
    runTo(g, g.race.track.length * laps + 1, use);
    assert(g.page == Page::Finish && g.race.ended);
    // Los botones de la meta se activan tras una breve espera.
    waitFor(g, finishGuard + .05f);
}
} // namespace prueba
