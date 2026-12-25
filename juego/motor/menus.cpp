#include "interfaz.h"
namespace kart::hud {
void Paint::map(const Track& track, float x, float y, float width, float height, bool drivers) {
    V center = (track.hi + track.lo) * .5f, size = track.hi - track.lo;
    float scale = std::min(width / size.x, height / size.z);
    auto at = [&](float d) { return V{x, y} + (track.get(d).p.flat() - center) * scale; };
    for (float thick : {10.f, 5.8f}) {
        // Cada tramo empieza en el borde donde acaba el anterior: sin muescas en las curvas.
        const Color c = thick == 10 ? night : ice;
        V prev = at(0), edge = fwd(track.get(0).yaw).right() * (thick * .5f);
        for (int j = 1; j <= 94; j++) {
            const float d = track.length * j / 94.f;
            V pt = at(d), next = fwd(track.get(d).yaw).right() * (thick * .5f);
            quad(point(prev + edge, c), point(pt + next, c), point(pt - next, c), point(prev - edge, c));
            prev = pt;
            edge = next;
        }
    }
    V start = at(0);
    rect(start.x, start.z, 5.7f, 14, lemon);
    V sc = at(track.shortcut.center);
    // Un rombo, para que el atajo no parezca otro kart.
    for (auto [size, c] : {std::pair{9.6f, night}, {6.4f, cyan}})
        quad(point({sc.x, sc.z - size}, c), point({sc.x + size, sc.z}, c), point({sc.x, sc.z + size}, c),
             point({sc.x - size, sc.z}, c));
    if (drivers) {
        for (int j = g.race.count - 1; j >= 0; j--) {
            auto& car = g.race.k[j];
            V mark = at(car.s);
            if (j) {
                disk(mark.x, mark.z, 6.1f, night);
                disk(mark.x, mark.z, 4.1f, kart::drivers[car.driver].suit);
            } else {
                float yaw = track.get(car.s).yaw;
                navigation(mark.x, mark.z, yaw, 15, night);
                navigation(mark.x, mark.z, yaw, 11.76f, lemon);
            }
        }
        if (g.mode == Mode::Clock && p.ghost && p.best[track.id].ready() &&
            p.best[track.id].time > g.race.timer) {
            V mark = at(p.best[track.id].get(g.race.timer).s);
            arc(mark.x, mark.z, 5, 3, 0, TAU, cyan);
        }
    } else {
        disk(start.x, start.z, 6.7f, lemon);
    }
}
void Paint::pick(bool isCup) {
    header(kart::modes[int(g.mode)], true);
    float ww = std::min(636.f, w * .484f), x = l + ww * .5f + 28, cr = r - w * .238f;
    float top = t + 115, mid = cy + 26;
    panel(x, mid, ww, 555);
    int id = p.route;
    if (!isCup) {
        float gap = (ww - 31) * .5f;
        // Un solo tamaño para los ocho nombres, el que necesita el más largo.
        float size = 26;
        for (const auto& route : routes)
            size = std::min(size, 26 * (gap - 68) / width(route.name, 26));
        for (int c = 0; c < 2; c++) {
            float u = x + (c - .5f) * gap;
            label(u, top + 42, cups[c], 24, c ? 0xffbe86 : cyan, gap - 16);
            for (int j = 0; j < 4; j++) {
                int k = c * 4 + j;
                float y = top + 106 + j * 84;
                bool selected = id == k;
                hot(Act::Track, u, y, gap - 10, 84, k);
                round(u, y, gap - 10, 68, 16,
                      selected                 ? lemon
                      : pressed(Act::Track, k) ? blue
                                               : slate,
                      255, selected ? 0xffae19 : 0x193860);
                disk(u - gap * .5f + 28, y, 14, selected ? navy : routes[k].accent);
                if (selected)
                    check(u - gap * .5f + 28, y, 13, lemon);
                else
                    label(u - gap * .5f + 28, y, number(k + 1), 21, night);
                label(u + 19, y, routes[k].name, size, selected ? navy : white, gap - 60);
            }
        }
        if (g.mode == Mode::Clock) {
            label(x, top + 432, "Tu récord", 25, cyan);
            digits(x, top + 492, clockString(p.best[id].time), 39, white);
        }
    } else {
        for (int c = 0; c < 2; c++) {
            float y = top + 114 + 188 * c;
            bool selected = c == g.cupId;
            hot(Act::Cup, x, y, ww - 42, 171, c);
            round(x, y, ww - 42, 171, 20,
                  selected               ? lemon
                  : pressed(Act::Cup, c) ? blue
                                         : slate,
                  255, selected ? 0xffb930 : 0x244268);
            float start = x - ww * .5f + 78;
            // El color indica la medalla ganada en la dificultad elegida, como en Trofeos.
            int medal = p.trophies[c][p.skill];
            disk(start, y, 45, 0x0b2548);
            cup(start, y, 31, medal == 1 ? lemon : medal == 2 ? ice : medal == 3 ? 0xff8a59 : 0x486488);
            Color col = selected ? navy : white;
            // El puesto también va escrito: el color solo no basta.
            if (medal)
                label(start, y + 64, number(medal) + "º", 24, col);
            // Una copa a medias lo dice en su tarjeta, elegida o no: el texto sube para hacerle sitio.
            bool running = p.cup[c].running();
            float up = running ? 8 : 0;
            label(x + 36, y - 52 - up, cups[c], 32, col, ww - 236);
            for (int row = 0; row < 2; row++) {
                int k = c * 4 + row * 2;
                label(x + 36, y - 5 - up + row * 39, string(routes[k].name) + " · " + routes[k + 1].name, 23,
                      col, ww - 200);
            }
            if (running)
                label(x + 36, y + 63, "En curso · prueba " + number(p.cup[c].next + 1) + " de 4", 22,
                      selected ? navy : lemon, ww - 236);
            if (selected)
                check(x + ww * .5f - 54, y - 54, 18, navy);
        }
    }
    auto& c = p.cup[g.cupId];
    bool resume = isCup && c.running();
    if (g.mode != Mode::Clock) {
        // Con una copa a medias, el selector solo decide la dificultad de una copa nueva.
        label(x, top + 427, resume ? "Dificultad de una copa nueva" : "Dificultad", 26, cyan, ww - 46);
        segment(Act::Level, x, top + 492, ww - 46, levels, p.skill);
    }
    int index = resume ? g.cupId * 4 + c.next : id;
    float rw = std::min(w * .427f, 541.f);
    float y = b - (resume ? 240 : 176);
    panel(cr, y, rw, 151, 23);
    if (!isCup) {
        // En pantallas estrechas cede el mapa, no la letra.
        const float mw = rw < 470 ? 80 : 129, tx = cr + mw * .5f + (rw < 470 ? 9 : 13);
        map(g.preview, cr - rw * .5f + mw * .5f + 19, y, mw, mw * .705f, false);
        label(tx, y - 37, routes[id].name, 33, white, rw - mw - 56);
        label(tx, y + 7, routes[id].zone, 23, cyan, rw - mw - 45);
        label(tx, y + 48, number(int(routes[id].length)) + " m · 3 vueltas", 23, soft, rw - mw - 56);
    } else {
        auto outfit = resume ? c.entrant : p.chosen;
        portrait(outfit.driver, cr - rw * .5f + 76, y, 117);
        // La copa a medias conserva a su piloto aunque el garaje haya cambiado.
        if (resume && (outfit.driver != p.chosen.driver || outfit.car != p.chosen.car ||
                       outfit.finish != p.chosen.finish)) {
            round(cr, y - 105, rw, 42, 16, night, 218);
            label(cr, y - 106,
                  string("Esta copa sigue con ") + drivers[outfit.driver].name + " · " +
                      vehicles[outfit.car].name,
                  23, lemon, rw - 30);
        }
        label(cr + 61, y - 38, resume ? "Prueba " + number(c.next + 1) + " de 4" : "Primera prueba", 24, cyan,
              rw - 153);
        label(cr + 61, y + 3, routes[index].name, 32, white, rw - 153);
        label(cr + 61, y + 44,
              string(drivers[outfit.driver].name) + " · " + levels[resume ? c.skill : p.skill], 23, ice,
              rw - 153);
    }
    if (resume) {
        float gap = rw * .5f;
        button(Act::Start, cr - gap * .5f, b - 93, gap - 8, 73, "Nueva copa", false, 0, 26);
        button(Act::ResumeCup, cr + gap * .5f, b - 93, gap - 8, 73, "Continuar", true, 0, 26);
    } else
        button(Act::Start, cr, b - 55, rw * .799f, 72, isCup ? "Empezar copa" : "¡A correr!", true, 0, 35);
}
void Paint::garage() {
    header("Garaje");
    button(Act::Back, r - 108, t + 49, 157, 59, "Listo", true, 1, 29);
    float left = l + w * .266f, ww = w * .492f, right = r - .5f * ww - 29;
    hot(Act::Rotate, left, cy - 36, w * .447f, 416);
    auto a = p.chosen;
    // En pantallas estrechas se encoge antes que tocar el panel de los pilotos.
    float lw = std::min(w * .424f, 2 * (right - ww * .5f - 12 - left));
    round(left, t + 107, lw * .82f, 55, 26, night, 226);
    label(left, t + 106, string(drivers[a.driver].name) + " · " + vehicles[a.car].name, 28, white, lw * .75f);
    // Con teclado o mando no se puede arrastrar.
    if (!g.keyFocus) {
        round(left, cy + 139, 262, 34, 16, night, 172);
        label(left, cy + 138, "Arrastra para girar", 23, white);
    }
    panel(left, b - 105, lw, 150, 22);
    auto& spec = vehicles[a.car];
    string stats[] = {"Velocidad", "Aceleración", "Agarre"};
    float values[] = {spec.top, spec.acc, spec.grip};
    for (int j = 0; j < 3; j++) {
        float y = b - 149 + j * 44;
        label(left - lw * .5f + 24, y, stats[j], 23, ice, lw * .368f, 0);
        float gap = (lw * .54f) / 10;
        for (int k = 0; k < 10; k++)
            round(left - lw * .081f + (k + .5f) * gap, y, gap - 3, 19, 4,
                  k < int(values[j]) ? (j == 0   ? lemon
                                        : j == 1 ? mint
                                                 : sky)
                                     : 0x41669a);
    }
    panel(right, cy + 28, ww, 581);
    float gap = (ww - 31) * .25f;
    for (int i = 0; i < 8; i++) {
        float x = right + (i % 4 - 1.5f) * gap, y = t + 166 + (i / 4) * 112;
        bool chosen = a.driver == i;
        hot(Act::Choose, x, y, gap - 8, 105, i);
        round(x, y, gap - 8, 105, 14,
              chosen                    ? lemon
              : pressed(Act::Choose, i) ? blue
                                        : slate,
              255, chosen ? 0xffad25 : 0x1e3961);
        portrait(i, x, y - 13, 78);
        round(x, y + 33, gap - 9, 34, 11, chosen ? 0xffca36 : night);
        label(x, y + 32, drivers[i].name, 23, chosen ? night : white, gap - 19);
        if (chosen) {
            disk(x + gap * .5f - 18, y - 37, 12, navy);
            check(x + gap * .5f - 18, y - 37, 11, cyan);
        }
    }
    gap = (ww - 31) / 3;
    for (int i = 0; i < 6; i++) {
        float x = right + (i % 3 - 1) * gap, y = t + 395 + (i / 3) * 99;
        bool chosen = a.car == i;
        hot(Act::Model, x, y, gap - 8, 91, i);
        round(x, y, gap - 8, 90, 14,
              chosen                   ? lemon
              : pressed(Act::Model, i) ? blue
                                       : slate,
              255, chosen ? 0xffb323 : 0x163359);
        portrait(8 + i, x, y - 17, 75);
        if (chosen) {
            disk(x + gap * .5f - 20, y - 29, 12, navy);
            check(x + gap * .5f - 20, y - 29, 11, cyan);
        }
        label(x, y + 28, vehicles[i].name, 23, chosen ? navy : white, gap - 16);
    }
    gap = (ww - 36) / 8;
    for (int i = 0; i < 8; i++) {
        float x = right + (i - 3.5f) * gap, y = t + 589;
        float rad = std::min(23.f, gap * .398f);
        hot(Act::Paint, x, y, gap - 3, 84, i);
        disk(x, y, rad + 4,
             i == a.finish                                                      ? white
             : pressed(Act::Paint, i)                                           ? sky
             : i == g.blockedPaint && !(g.keyFocus && g.focusAct == Act::Paint) ? lemon
                                                                                : night);
        disk(x, y, rad, paint(a.car, i));
        if (!p.unlocked(i)) {
            disk(x, y, rad, night, 127);
            arc(x, y - 4, 6, 3, -PI * .5f, PI * .5f, white);
            round(x, y + 4, 18, 14, 2, white);
        } else if (i == a.finish) {
            disk(x, y, rad * .66f, night, 180);
            check(x, y, rad * .74f, white);
        }
    }
    const char* unlock[] = {"",
                            "",
                            "",
                            "",
                            "Gana una carrera",
                            "Completa un contrarreloj",
                            "Gana una copa",
                            "Sube al podio en las dos copas"};
    // Con teclado o mando el rótulo sigue a la pintura señalada, sin tener que pulsarla.
    const Button* now = g.keyFocus && g.focusAct == Act::Paint ? g.focused() : nullptr;
    const int blocked = !now ? g.blockedPaint : p.unlocked(now->value) ? -1 : now->value;
    string caption = blocked < 0 ? string("Pintura · ") + finishes[now ? now->value : a.finish]
                                 : string(finishes[blocked]) + " · " + unlock[blocked];
    label(right, t + 644, caption, 22, blocked < 0 ? cyan : lemon, ww - 42);
}
void Paint::settings() {
    rect(s.w * .5f, s.h * .5f, s.w, s.h, night, 149);
    header("Ajustes");
    float ww = std::min(921.f, w - 70);
    // Seis filas y dos líneas de ayuda. El paso deja un respiro entre las zonas táctiles, de
    // 84 unidades: con teclas, el foco no salta de lado a la fila vecina.
    panel(cx, cy + 37, ww, 586);
    float x = cx + ww * .194f, ww2 = ww * .535f;
    const char* gas[] = {"Automática", "Manual"};
    // Para zurdos: las flechas pasan a la derecha y los pedales a la izquierda.
    const char* sides[] = {"Normales", "Invertidos"};
    const char* labels[] = {"Aceleración", "Ayuda al giro",     "Mandos",
                            "Música",      "Efectos de sonido", "Fantasma"};
    bool states[] = {p.automatic, false, !p.mirror, p.music, p.sound, p.ghost};
    Act keys[] = {Act::Automatic, Act::Aid, Act::Mirror, Act::Music, Act::Sound, Act::Ghost};
    for (int i = 0; i < 6; i++) {
        float y = t + 150 + i * 86;
        label(cx - ww * .5f + 44, y, labels[i], 29, white, ww * .321f, 0);
        if (i == 1)
            segment(keys[i], x, y, ww2, assists, p.aid);
        else {
            hot(keys[i], x, y, ww2 - 8, 84);
            if (i == 0 || i == 2) {
                // Dos modos, no un sí o no: se ven los dos y un toque cambia al otro.
                const char* const* modes = i ? sides : gas;
                for (int j = 0; j < 2; j++)
                    chip(keys[i], x + (j - .5f) * ww2 * .5f, y, ww2 * .5f - 7, 53, modes[j], states[i] == !j,
                         0, 24);
            } else
                chip(keys[i], x, y, ww2 - 8, 57, states[i] ? "Sí" : "No", states[i], 0, 27);
        }
    }
    const char* aids[] = {"Sin ayuda: giras tú en cada curva",
                          "Ayuda suave: el kart acompaña la curva. Gira para no perder velocidad",
                          "Ayuda alta: el kart sigue la curva. Gira para no perder velocidad"};
    // Con teclado o mando se describe la ayuda señalada, sin tener que elegirla.
    const int shown = g.keyFocus && g.focusAct == Act::Aid ? g.focusValue : p.aid;
    label(cx, b - 84, aids[std::clamp(shown, 0, 2)], 24, soft, ww - 63);
    // La segunda línea explica Mandos o Fantasma si es la última fila tocada o la enfocada con
    // teclas, y la aceleración en los demás casos.
    Act row = g.settingsRow;
    if (g.keyFocus)
        for (Act k : keys)
            if (g.focusAct == k)
                row = k;
    label(cx, b - 56,
          row == Act::Mirror  ? (p.mirror ? "Mandos invertidos: flechas a la derecha y pedales a la izquierda"
                                          : "Mandos normales: flechas a la izquierda y pedales a la derecha")
          : row == Act::Ghost ? (p.ghost ? "Fantasma: tu mejor carrera corre contigo en contrarreloj"
                                         : "Sin fantasma: en contrarreloj solo ves el crono y tu récord")
          : g.keyFocus        ? (p.automatic ? "Aceleración automática: flecha abajo o B para frenar"
                                             : "Aceleración manual: flecha arriba o A para acelerar")
          : p.automatic       ? "Aceleración automática: mantén Freno para parar"
                              : "Aceleración manual: mantén Gas o Derrape para acelerar",
          24, soft, ww - 63);
}
void Paint::records() {
    rect(s.w * .5f, s.h * .5f, s.w, s.h, night, 147);
    header("Trofeos y récords");
    float gap = std::min(w * .47f, 647.f);
    for (int c = 0; c < 2; c++) {
        float x = cx + (c - .5f) * gap;
        float ww = gap - 22;
        panel(x, cy + 20, ww, 521);
        label(x, t + 166, cups[c], 34, c ? 0xffbc8b : cyan, ww - 45);
        for (int j = 0; j < 3; j++) {
            int medal = p.trophies[c][j];
            float xx = x + (j - 1) * ww * .305f;
            cup(xx, t + 224, 27, medal == 1 ? lemon : medal == 2 ? ice : medal == 3 ? 0xff8a59 : 0x486488);
            label(xx, t + 273, medal ? string(levels[j]) + " · " + number(medal) + "º" : string(levels[j]),
                  23, medal ? white : soft, ww * .284f);
        }
        // Una línea separa las medallas de la tabla: sus cabeceras no se leen con las dificultades.
        rect(x, t + 302, ww - 32, 2, soft, 90);
        label(x + ww * .115f, t + 329, "Puesto", 21, cyan);
        label(x + ww * .33f, t + 329, "Récord", 21, cyan);
        for (int j = 0; j < 4; j++) {
            float y = t + 375 + j * 68;
            int id = 4 * c + j;
            round(x, y, ww - 32, 59, 12, night, 155);
            label(x - ww * .5f + 31, y, routes[id].name, 24, white, ww * .416f, 0);
            label(x + ww * .115f, y, p.podium[id] ? number(p.podium[id]) + "º" : "-", 23, lemon);
            digits(x + ww * .33f, y, clockString(p.best[id].time), 24, cyan, ww * .26f);
        }
    }
    bold(cx, b - 42, number(p.wins) + (p.wins == 1 ? " victoria" : " victorias"), 23, white, w - 62);
}
} // namespace kart::hud
