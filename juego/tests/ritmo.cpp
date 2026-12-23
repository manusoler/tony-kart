#include "conducir.h"
using namespace prueba;

namespace {
struct Result {
    float time;
    int position, shortcuts;
};
// Dos entradas para la misma parrilla. Se mantiene la misma lógica de uso de objetos en ambas.
Result run(int id, int car, int difficulty, bool steer) {
    Game g;
    g.init();
    auto& p = g.profile;
    p.tutorial = false;
    p.route = id;
    p.skill = difficulty % 3;
    p.chosen = {id, car, 0};
    g.seed = 109 + car + id * 57;
    g.mode = difficulty == 3 ? Mode::Clock : Mode::Quick;
    g.begin(false);
    Hands driver;
    const auto& player = g.race.k[0];
    const auto& t = g.race.track;
    int shortcuts = 0;
    for (int f = 0; f < 210 * 30 && g.page == Page::Running; f++) {
        driver.drive(g, steer);
        float before = t.local(player.s);
        g.step(1.f / 30);
        if (fabsf(player.d) > t.half && before < t.shortcut.center && t.local(player.s) >= t.shortcut.center)
            ++shortcuts;
    }
    assert(g.page == Page::Finish);
    return {g.race.finishTime, g.race.position(), shortcuts};
}
} // namespace
int main() {
    constexpr int n = tracks * cars;
    int wins[3]{};
    for (int level = 0; level <= 3; level++) {
        int better = 0, shortcuts = 0;
        float gain = 0;
        for (int id = 0; id < tracks; id++) {
            for (int car = 0; car < cars; car++) {
                auto base = run(id, car, level, false);
                auto active = run(id, car, level, true);
                if (level != 3 && active.position == 1)
                    ++wins[level];
                float diff = base.time - active.time;
                gain += diff;
                better += diff > 0;
                shortcuts += active.shortcuts;
                assert(base.shortcuts == 0 || level != 3);
            }
        }
        printf(
            "%s. El control activo mejora %d de %d tiempos, recorta %.2f s de media y toma %d de %d atajos.",
            level == 3 ? "Contrarreloj" : levels[level], better, n, gain / n, shortcuts, laps * n);
        if (level != 3)
            printf(" %d victorias.", wins[level]);
        puts("");
        assert(gain / n > 4 && better > n * .8f && shortcuts > n * 2);
    }
    // Con coches parejos el conductor activo gana casi siempre hasta Sport. Experto sigue exigiendo más.
    assert(wins[0] >= wins[1] && wins[1] > wins[2] * 2 && wins[2] > 0);
}
