#pragma once
#include "mando.h"
namespace prueba {
// Conductor de las grabaciones. Únicamente mueve dedos sobre las flechas, el derrape y el objeto.
struct Hands {
    float reaction = 0, slide = 0, rest = 0;
    int direction = 0;
    void hold(Game& g, int id, Act a, bool on) {
        if (on != g.held(a))
            finger(g, id, on ? 0 : 1, a);
    }
    void drive(Game& g, bool steer = true) {
        if (g.page != Page::Running)
            return;
        auto& run = g.race;
        auto& p = run.k[0];
        auto& t = run.track;
        if (run.start > 0 || g.resumeTime > 0)
            return;
        const float gap = t.delta(t.shortcut.center, p.s);
        float s = t.local(p.s);
        float dt = 1.f / 30;
        if (p.item != None && !p.spin) {
            reaction += dt;
            // Enseñar el objeto el tiempo suficiente para poder reconocerlo.
            if (reaction > 1.17f && (p.item != Horn || p.dodge || reaction > 2.32f)) {
                tap(g, Act::Use);
                reaction = 0;
            }
        } else
            reaction = 0;
        if (!steer)
            return;
        rest = std::max(0.f, rest - dt);
        if (p.spin > 0 || p.speed < 11)
            slide = 0;
        if (gap < 56 && gap > 50)
            slide = 0;
        if (slide <= 0 && p.speed > 13 && !p.spin && !p.height && p.s > 46) {
            float target = 0;
            bool available = false;
            auto seek = [&](Feature f) {
                float ahead = t.delta(f.s, p.s);
                if (ahead > 0 && ahead < std::clamp(p.speed * .791f, 12.f, 23.f) && fabsf(f.d) < t.half) {
                    available = true;
                    target = f.d;
                }
            };
            for (auto f : t.pads)
                seek(f);
            for (auto f : t.jumps)
                seek(f);
            if (gap < 49 && gap > 30) {
                direction = int(t.shortcut.side);
                slide = .71f;
                rest = 3.12f;
            } else if (available && !rest && fabsf(p.d - target) > 1.42f && fabsf(gap) > 48) {
                direction = target > p.d ? 1 : -1;
                slide = std::clamp(.113f * fabsf(target - p.d), .14f, .48f);
                rest = 1.55f;
            } else if (!rest && !available && !p.boost && fabsf(gap) > 73 && s > 39 && s < t.length - 50) {
                float c = t.curvature(p.s + 5, 23);
                if (fabsf(c) > .017f && p.d * c < .031f) {
                    direction = c > 0 ? 1 : -1;
                    slide = .59f;
                    rest = 2.98f;
                }
            }
        }
        hold(g, 0, Act::Left, slide > 0 && direction < 0);
        hold(g, 1, Act::Right, slide > 0 && direction > 0);
        hold(g, 2, Act::Drift, slide > 0 && (g.held(Act::Drift) || slide >= .49f));
        slide = std::max(0.f, slide - dt);
    }
};
// Completa la carrera conduciendo: en ninguna dificultad se gana ya sin girar.
inline void driveFinish(Game& g) {
    Hands hands;
    for (int j = 0; j < 230 * 30 && g.page == Page::Running; j++) {
        hands.drive(g);
        g.step(1.f / 30);
    }
    g.touch(3, 0, 0, 0);
    assert(g.page == Page::Finish && g.race.ended);
    waitFor(g, finishGuard + .05f);
}
} // namespace prueba
