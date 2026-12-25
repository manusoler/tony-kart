#include "interfaz.h"
namespace kart::hud {
void Paint::pause() {
    rect(s.w * .5f, s.h * .5f, s.w, s.h, night, 145);
    float ww = std::min(w - 100, 707.f);
    panel(cx, cy, ww, 568);
    label(cx, cy - 208, "Pausa", 53, white);
    label(cx, cy - 146, string(routes[g.race.track.id].name) + " · " + kart::modes[int(g.mode)], 25, cyan,
          ww - 53);
    button(Act::Resume, cx, cy - 47, ww - 135, 77, "Seguir", true, 0, 35);
    float gap = (ww - 114) * .5f;
    // Zonas activas más altas que el dibujo en los cuatro botones secundarios.
    hot(Act::Reset, cx - gap * .5f, cy + 54, gap - 17, 88);
    hot(Act::Recover, cx + gap * .5f, cy + 54, gap - 17, 88);
    hot(Act::Options, cx - gap * .5f, cy + 149, gap - 17, 88);
    hot(Act::Retire, cx + gap * .5f, cy + 149, gap - 17, 88);
    button(Act::Reset, cx - gap * .5f, cy + 54, gap - 17, 66, "Reiniciar", false, 0, 28);
    button(Act::Recover, cx + gap * .5f, cy + 54, gap - 17, 66, "Recolocar", false, 0, 28);
    button(Act::Options, cx - gap * .5f, cy + 149, gap - 17, 66, "Ajustes", false, 0, 28);
    button(Act::Retire, cx + gap * .5f, cy + 149, gap - 17, 66, "Salir", false, 0, 28);
    label(cx, cy + 231, "La carrera se detiene mientras estás aquí.", 23, soft, ww - 80);
}
void Paint::confirm() {
    bool erase = g.page == Page::Replace;
    rect(s.w * .5f, s.h * .5f, s.w, s.h, night, 163);
    panel(cx, cy, 773, 360);
    bool again = !erase && g.resetting;
    label(cx, cy - 101,
          erase   ? "¿Empezar de nuevo?"
          : again ? "¿Reiniciar la carrera?"
                  : "¿Salir de la carrera?",
          42, white, 696);
    string msg = erase   ? "Se borrarán los puntos de la " + string(cups[g.cupId]) + " en curso."
                 : again ? "Volverás a la parrilla de salida."
                 : g.mode == Mode::Cup ? "Conservarás los puntos de las pruebas terminadas."
                                       : "Perderás el progreso de esta carrera.";
    label(cx, cy - (erase ? 38 : 20), msg, 26, ice, 688);
    if (erase)
        label(cx, cy + 4, string("La nueva copa se correrá en ") + levels[p.skill] + ".", 26, ice, 688);
    // «Volver» queda bajo el botón de la pausa que abre este aviso: «Salir» a la derecha y
    // «Reiniciar» a la izquierda. Un doble toque no confirma.
    float side = again ? -1 : 1;
    button(Act::Confirm, cx - side * 157, cy + 86, 281, 70,
           erase   ? "Nueva copa"
           : again ? "Reiniciar"
                   : "Salir");
    button(Act::Back, cx + side * 157, cy + 86, 281, 70, "Volver", true);
}
void Paint::finish() {
    auto& run = g.race;
    float ww = w * .469f, x = r - ww * .5f - 31, xl = l + w * .257f;
    gradient(s.w * .5f, s.h * .5f, s.w, s.h, night, 7, 92, true);
    int place = run.position();
    bool clock = g.mode == Mode::Clock, inCup = g.mode == Mode::Cup;
    round(xl, t + 86, w * .407f, 101, 27, night, 223);
    label(xl, t + 66,
          clock        ? (g.record ? "¡Nuevo récord!" : "¡Meta!")
          : place == 1 ? "¡Victoria!"
                       : number(place) + "º puesto",
          43, lemon, w * .381f);
    label(xl, t + 113, string(routes[run.track.id].name) + " · " + clockString(run.finishTime), 23, white,
          w * .369f);
    panel(x, cy - 24, ww, 559);
    if (clock) {
        label(x, t + 130, "Contrarreloj", 39, white, ww - 47);
        // Cada vuelta es la diferencia entre dos pasos por meta redondeados: así suman el total.
        float sum = 0;
        for (int j = 0; j < 3; j++) {
            const int from = hundredths(sum);
            sum = j < 2 ? sum + run.splits[j] : run.finishTime;
            float y = t + 215 + 68 * j;
            round(x, y, ww - 63, 54, 13, night, 182);
            label(x - ww * .2f, y, "Vuelta " + number(j + 1), 25, white);
            digits(x + ww * .19f, y, clockString(float(hundredths(sum) - from) / 100), 26, cyan, ww * .36f);
        }
        // La primera marca de un circuito no tiene otra con la que compararse.
        const bool first = g.record && g.previousBest <= 0;
        label(x, t + 449, first ? "Tu primer récord" : g.record ? "Récord anterior" : "Tu récord", 25, soft);
        digits(x, t + 503, clockString(first ? run.finishTime : g.previousBest), 37, white);
        // La diferencia con el récord es el dato que anima a repetir.
        string note = g.record ? "Fantasma guardado" : "Sigue probando";
        if (g.previousBest > 0 && run.finishTime > 0) {
            const int apart = abs(hundredths(run.finishTime) - hundredths(g.previousBest));
            char gap[24];
            snprintf(gap, sizeof(gap), "%d.%02d s", apart / 100, apart % 100);
            if (apart) {
                const string much = apart < 6000 ? gap : clockString(apart * .01f);
                note = g.record ? "Fantasma guardado · " + much + " menos" : "A " + much + " del récord";
            } else if (!g.record)
                note = "Has igualado tu récord";
        }
        label(x, t + 563, note, 23, lemon, ww - 44);
    } else {
        auto order = run.order();
        auto& current = p.cup[g.cupId];
        label(x, t + 95, inCup ? cups[g.cupId] : "Clasificación", 36, white, ww - 32);
        if (inCup)
            label(x, t + 138, "Prueba " + number(current.next) + " de 4", 22, cyan);
        for (int j = 0; j < pilots; j++) {
            auto& car = run.k[order[j]];
            float y = t + 187 + j * 53;
            Color fg = order[j] ? white : navy;
            round(x, y, ww - 37, 48, 13, order[j] ? night : lemon, order[j] ? 158 : 255);
            label(x - ww * .403f, y, number(j + 1) + "º", 23, fg);
            portrait(car.driver, x - ww * .297f, y, 46);
            label(x - ww * .227f, y, drivers[car.driver].name, 26, fg, ww * .317f, 0);
            label(x + ww * .256f, y,
                  inCup ? "+" + number(points[j]) + (points[j] == 1 ? " pt" : " pts")
                        : vehicles[car.car].name,
                  23, order[j] ? soft : navy, ww * .32f);
        }
    }
    if (g.newPaints) {
        // Una misma meta puede desbloquear varias pinturas: se nombran todas.
        int count = 0, last = 0;
        for (int j = 0; j < 8; j++)
            if (g.newPaints >> j & 1) {
                count++;
                last = j;
            }
        string names;
        for (int j = 0, k = 0; j < 8; j++)
            if (g.newPaints >> j & 1) {
                if (k)
                    names += j == last ? " y " : ", ";
                names += finishes[j];
                k++;
            }
        round(xl, b - 79, w * .387f, 49, 17, navy, 227);
        label(xl, b - 79,
              (count > 2   ? "Nuevas: "
               : count > 1 ? "Nuevas pinturas · "
                           : "Nueva pintura · ") +
                  names,
              24, cyan, w * .364f);
    }
    if (inCup && p.cup[g.cupId].finished())
        button(Act::Places, x, b - 54, ww - 13, 68, "Resultado final", true, 0, 28);
    else if (inCup) {
        float gap = ww * .5f;
        button(Act::Menu, x - gap * .5f, b - 54, gap - 13, 68, "Inicio", false, 0, 28);
        button(Act::Places, x + gap * .5f, b - 54, gap - 13, 68, "Ver puntos", true, 0, 28);
    } else {
        // «Circuitos» lleva a elegir otro recorrido sin pasar por la portada.
        float gap = ww / 3;
        button(Act::Menu, x - gap, b - 54, gap - 11, 68, "Inicio", false, 0, 25);
        button(Act::Circuits, x, b - 54, gap - 11, 68, "Circuitos", false, 0, 25);
        button(Act::Replay, x + gap, b - 54, gap - 11, 68, "Repetir", true, 0, 25);
    }
}
void Paint::standings() {
    auto& c = p.cup[g.cupId];
    auto order = c.standings();
    bool last = c.finished();
    float ww = w * .464f, x = r - ww * .5f - 31, xl = l + w * .258f;
    const int pos = c.place();
    // La pastilla empieza a la derecha del botón de volver.
    float pw = std::min(w * .39f, 2 * (xl - l - 108));
    round(xl, t + 87, pw, 98, 25, night, 227);
    // En el podio el trofeo va dentro del rótulo, sin tapar el kart.
    const bool podium = last && pos <= 3;
    const float xt = xl + (podium ? 38 : 0), tw = pw - (podium ? 116 : 40);
    if (podium)
        cup(xl - pw * .5f + 49, t + 85, 34, pos == 1 ? lemon : pos == 2 ? ice : 0xff9f58);
    label(xt, t + 66, cups[g.cupId], 35, white, tw);
    // El nombre encoge si no cabe: la línea de debajo nunca queda más grande.
    const float title = 35 * std::min(1.f, tw / width(cups[g.cupId], 35));
    label(xt, t + 113,
          !last      ? "Prueba " + number(c.next) + " de 4"
          : pos == 1 ? string("¡Copa ganada!")
                     : number(pos) + "º en la copa",
          std::min(title * .85f, last && pos == 1 ? 29.f : 24.f), lemon, tw);
    panel(x, cy - 23, ww, 552);
    label(x, t + 111, last ? "Resultado final" : "Clasificación general", 34, white, ww - 43);
    for (int j = 0; j < 8; j++) {
        float y = t + 178 + j * 54;
        int id = order[j];
        bool me = id == c.entrant.driver;
        round(x, y, ww - 38, 49, 15, me ? lemon : night, me ? 255 : 174);
        Color fg = me ? navy : white;
        label(x - ww * .389f, y, number(j + 1) + "º", 24, fg);
        portrait(id, x - ww * .28f, y, 47);
        label(x - ww * .205f, y, drivers[id].name, 27, fg, ww * .319f, 0);
        label(x + ww * .29f, y, number(c.scores[id]) + (c.scores[id] == 1 ? " pt" : " pts"), 24,
              me ? navy : cyan, ww * .284f);
    }
    button(Act::NextRound, x, b - 57, ww - 62, 69, last ? "Terminar copa" : "Siguiente carrera", true, 0, 29);
    circle(Act::Back, l + 57, t + 54, 35);
}
} // namespace kart::hud
