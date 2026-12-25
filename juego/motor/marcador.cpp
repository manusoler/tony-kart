#include "interfaz.h"
namespace kart::hud {
void Paint::badge(Item it, float x, float y, float a) {
    auto pt = [&](float u, float v) { return V{x + u * a, y + v * a}; };
    auto ln = [&](float u, float v, float u2, float v2, float h, Color c) {
        line(pt(u, v), pt(u2, v2), h * a, c);
    };
    switch (it) {
        case None:
            // La ranura vacía no lleva signo: «?» queda para la ayuda de la portada.
            break;
        case Boost:
            arrow(x, y - a * .188f, 0, a * .97f, white, .291f);
            arrow(x, y + a * .442f, 0, a * .97f, lemon, .291f);
            break;
        case Shield:
            for (int j = 0; j < 10; j++) {
                float b = TAU * j / 10;
                ln(.69f * cosf(b), .69f * sinf(b), cosf(b), sinf(b), .108f, lemon);
            }
            disk(x, y, a * .602f, lemon);
            star2(x, y, a * .431f, white);
            break;
        case Tomato:
            disk(x, y + .133f * a, .811f * a, 0xff4630);
            star2(x, y - .594f * a, a * .47f, 0x68ec61);
            disk(x - a * .301f, y - .126f * a, .156f * a, white);
            ln(.022f, -.619f, .122f, -.982f, .13f, mint);
            break;
        case Oil:
            tri(pt(0, -.979f), pt(-.641f, .038f), pt(.672f, .041f), 0xc47bff);
            disk(x, y + .182f * a, .68f * a, 0xc47bff);
            ln(-.33f, .081f, -.281f, .362f, .148f, white);
            break;
        case Horn:
            tri(pt(-.82f, 0), pt(.291f, -.756f), pt(.291f, .756f), lemon);
            disk(x - .538f * a, y, .289f * a, redCoral);
            for (float b : {-.535f, 0.f, .535f})
                ln(.573f, b, .927f, b * 1.336f, .132f, white);
            break;
        case Magnet:
            arc(x, y, a * .541f, .418f * a, PI * .5f, PI * 1.5f, 0xff427e);
            for (float d : {-1.f, 1.f}) {
                ln(d * .541f, .028f, d * .541f, -.601f, .416f, 0xff427e);
                rect(x + d * .541f * a, y - .688f * a, a * .431f, .351f * a, white);
            }
            break;
    }
}
void Paint::intro() {
    auto& track = g.race.track;
    auto& route = routes[track.id];
    float k = sat(g.since / introDuration);
    gradient(s.w * .5f, s.h - 85, s.w, 381, night, 0, 226);
    float start = l + 54 - (1 - smooth(g.since / .38f)) * 40;
    float center = start + 75;
    round(center, b - 95, 159, 126, 22, night, 218);
    map(track, center, b - 95, 118, 86, false);
    string category = g.mode == Mode::Cup
                          ? string(cups[g.cupId]) + " · Prueba " + number(track.id % 4 + 1) + " de 4"
                          : kart::modes[int(g.mode)];
    float room = w - 524;
    // Los rótulos van sobre una pastilla: los circuitos de día son claros.
    float len = std::min(room, std::max(width(category.c_str(), 25),
                                        std::max(width(route.name, 54), width(route.zone, 26)))) +
                44;
    round(start + 163 + len * .5f, b - 95, len, 150, 22, night, 190);
    label(start + 185, b - 151, category, 25, lemon, room, 0);
    label(start + 185, b - 96, route.name, 54, white, room, 0);
    label(start + 185, b - 43, route.zone, 26, cyan, room, 0);
    button(Act::Grid, r - 135, b - 78, 208, 69, "Saltar", false, 0, 29);
    if (k > .0001f)
        rect(s.w * .5f * k, s.h - 3, s.w * k, 6, cyan);
}
void Paint::race() {
    auto& run = g.race;
    auto& driver = run.k[0];
    auto& tr = run.track;
    bool clock = g.mode == Mode::Clock;
    float x0 = s.L + 27, top = s.T + 22, x1 = s.R - 27, bottom = s.B - 33;
    gradient(s.w * .5f, top + 14, s.w, 144, night, 145, 0);
    circle(Act::Pause, x1 - 36, top + 36, 35);
    float h = 135;
    round(x1 - 219, top + h * .5f, 218, h, 22, night, 190);
    map(tr, x1 - 219, top + h * .5f, 179, 103, true);
    if (!clock) {
        round(x0 + 69, top + 51, 138, 102, 24, night, 218);
        float yy = top + 52;
        label(x0 + 47, yy, number(run.position()), 83, lemon);
        label(x0 + 87, yy - 14, "º", 42, lemon);
        label(x0 + 105, yy + 22, "/8", 25, white);
    }
    float lx = x0 + (clock ? 93 : 246);
    round(lx, top + 30, 185, 60, 21, night, 221);
    flag(lx - 63, top + 31, 16);
    label(lx + 18, top + 31, "Vuelta " + number(std::min(laps, driver.lap + 1)) + "/3", 24, white, 125);
    if (!clock) {
        // El nombre empieza donde la pastilla de la vuelta: uno largo no pisa el recuadro del puesto.
        const float len = std::min(204.f, width(routes[tr.id].name, 24)) + 26, nx = lx - 92.5f + len * .5f;
        round(nx, top + 85, len, 36, 13, night, 170);
        label(nx, top + 85, routes[tr.id].name, 24, white, 204);
    } else {
        round(lx + 13, top + 98, 211, 52, 15, night, 206);
        digits(lx + 13, top + 98, "Récord " + clockString(g.previousBest), 24, cyan, 191);
    }
    round(cx, top + 30, 211, 60, 21, night, 221);
    digits(cx, top + 30, run.timer ? clockString(run.timer) : "0:00.00", 34, white, 180);
    // Los avisos del centro bajan cuando la diferencia con el fantasma ocupa su sitio.
    float notice = top + 142;
    if (clock && p.best[tr.id].ready() && p.ghost && g.previousBest > run.timer && run.timer > 1) {
        notice = top + 164;
        float diff = driver.s - p.best[tr.id].get(run.timer).s;
        // El signo y el color salen del valor redondeado: nunca «-0 m».
        int mt = int(roundf(diff));
        round(cx, top + 92, 184, 43, 17, night, 193);
        const char* sign = mt > 0 ? "+" : mt < 0 ? "-" : "";
        Color tone = mt > 0 ? cyan : mt < 0 ? lemon : white;
        label(cx, top + 92, sign + number(abs(mt)) + " m", 23, tone, 161);
    }
    float scale = std::min(1.05f, (s.R - s.L) / 1200.f);
    // El icono y el rótulo encogen con el botón en pantallas estrechas.
    const float fit = std::min(1.f, scale);
    // Mientras se pide girar, late el borde de la flecha que hay que pulsar.
    const float bend = run.track.curvature(driver.s + 4, 17);
    const bool turn = driver.coax() && driver.warn <= 0;
    const float beat = .5f + .5f * sinf(g.time * 9);
    auto control = [&](Act a, float x, float y, float ww, float hh, Color c, Color end, const char* name) {
        bool active = g.held(a);
        hot(a, x, y, ww + 5, hh + 8);
        round(x, y + 6, ww + 5, hh + 4, 32, night, 155);
        if (turn && a == (bend > 0 ? Act::Right : Act::Left))
            round(x, y, ww + 16 + 6 * beat, hh + 16 + 6 * beat, 38, lemon, int(150 + 105 * beat));
        round(x, y, ww + 4, hh + 4, 32, white, 221);
        round(x, y, ww, hh, 30, active ? 0x0fa6de : c, active ? 254 : 217, active ? 0x0064b3 : end);
        if (a == Act::Left || a == Act::Right)
            arrow(x, y, a == Act::Left ? -PI * .5f : PI * .5f, 64 * fit, white, .298f);
        else {
            Color fg = (a == Act::Drift || a == Act::Gas) && !active ? navy : white;
            if (a == Act::Gas || a == Act::Brake)
                arrow(x, y - 16 * fit, a == Act::Gas ? 0 : PI, 39 * fit, fg, .316f);
            if (a == Act::Drift) {
                for (int j = -1; j < 2; j++)
                    arc(x + (j * 16 - 22) * fit, y - 26 * fit, 31 * fit, 6 * fit, .45f, 2.52f, fg, 255, 12);
            }
            label(x, y + hh * .251f, name, 23 * std::max(.92f, fit), fg, ww - 6);
        }
    };
    float y = bottom - 64 * scale;
    // Con los mandos invertidos, para zurdos, cada grupo pasa al lado contrario como en un
    // espejo. Las dos flechas conservan su orden: la izquierda sigue a la izquierda.
    auto side = [&](float x) { return p.mirror ? x0 + x1 - x : x; };
    for (int j = 0; j < 2; j++)
        control(j ? Act::Right : Act::Left, side(x0 + (67 + 144 * (p.mirror ? 1 - j : j)) * scale), y,
                131 * scale, 127 * scale, 0x254972, 0x10233e, "");
    if (p.automatic) {
        control(Act::Brake, side(x1 - 227 * scale), y + 8 * scale, 106 * scale, 111 * scale, 0xc22f1c,
                0xc2182d, "FRENO");
        control(Act::Drift, side(x1 - 80 * scale), y, 157 * scale, 128 * scale, 0xffeb46, 0xff9a15,
                "DERRAPE");
    } else {
        control(Act::Brake, side(x1 - 301 * scale), y + 7 * scale, 96 * scale, 111 * scale, 0xc22f1c,
                0xc2182d, "FRENO");
        control(Act::Drift, side(x1 - 181 * scale), y, 121 * scale, 127 * scale, 0xffeb46, 0xff9a15,
                "DERRAPE");
        control(Act::Gas, side(x1 - 54 * scale), y, 106 * scale, 127 * scale, 0x11df96, 0x008f82, "GAS");
    }
    if (!clock) {
        Item it = driver.item;
        float xx = x1 - 79 * scale, yy = bottom - 218 * scale;
        float rad = (it ? 61 : 51) * scale;
        hot(Act::Use, xx, yy, 142 * scale, 145 * scale);
        disk(xx, yy + 3, rad + 4, night, 159);
        disk(xx, yy, rad + 3, it ? lemon : ice, 213);
        disk(xx, yy, rad, it ? navy : night, it ? 246 : 174);
        // Mientras gira la ruleta no se adelanta ni el color ni el nombre del objeto.
        const bool settled = it && driver.take <= 0;
        if (settled)
            arc(xx, yy, rad - 5, 4, 0, TAU, itemColors[it]);
        badge(driver.take > 0 ? Item(1 + int(driver.take * 44) % 6) : it, xx, yy, rad * .571f);
        if (settled) {
            float len = std::min(206.f, width(itemNames[it], 23) + 24);
            float lx = std::min(xx, s.R - 8 - len * .5f);
            round(lx, yy - rad - 21, len, 37, 13, night, 207);
            label(lx, yy - rad - 21, itemNames[it], 23, lemon, len - 9);
        }
    }
    // El golpe contra un muro también se ve: la velocidad se tiñe mientras dura.
    const bool hit = driver.bump > .25f;
    round(cx, bottom - 13, 159, 47, 19, hit ? deepCoral : night, hit ? 255 : 207);
    digits(cx - 31, bottom - 14, number(int(driver.speed * 3.6f + .5f)), 32, white, 66);
    label(cx + 42, bottom - 11, "km/h", 23, hit ? white : cyan);
    // Sin girar en una curva con ayuda, el kart afloja: se avisa pasado un momento.
    // La flecha apoyada se avisa en cuanto deja de contar, también en recta.
    // Mientras una pulsación nueva no contaría, no se pide girar: primero, soltar.
    const bool pinned = driver.warn > 0 || (driver.idle > .8f && driver.deaf());
    // Tras un turbo de derrape, el siguiente tarda en cargar: se dice, para no confundirlo con una recta.
    const bool resting = driver.slide && driver.cool > 0 && driver.drift <= 0;
    const bool hint = driver.idle > .8f || pinned;
    // El rebufo se anuncia rodando: en la parrilla siempre hay un kart delante.
    const bool draft = driver.dodge > 0 && driver.speed > 15;
    if (driver.slide || driver.boost > 0 || driver.shield > 0 || driver.magnet > 0 || draft || hint) {
        // El derrape se anuncia aunque todavía no cargue; el segundo nivel cambia de texto y de color.
        string tag = pinned          ? "¡Suelta la flecha!"
                     : resting       ? "Recargando"
                     : driver.slide  ? (driver.drift >= 1.35f  ? "¡Turbo doble!"
                                        : driver.drift >= .46f ? "¡Suelta!"
                                                               : "Derrape")
                     : hint          ? "¡Gira!"
                     : driver.boost  ? "Turbo"
                     : driver.shield ? "Escudo"
                     : driver.magnet ? "Imán"
                                     : "Rebufo";
        float progress = pinned          ? 0
                         : resting       ? 1 - sat(driver.cool / (1.64f + driftRest))
                         : driver.slide  ? sat(driver.drift / 1.35f)
                         : hint          ? 0
                         : driver.boost  ? sat(driver.boost / 2.6f)
                         : driver.shield ? driver.shield / 6.5f
                         : driver.magnet ? driver.magnet / 4.8f
                                         : 0;
        Color col = pinned                 ? lemon
                    : resting              ? soft
                    : driver.slide         ? (driver.drift >= 1.35f ? 0xff67cc : cyan)
                    : driver.boost || hint ? lemon
                                           : cyan;
        // En pantallas estrechas la pastilla se ajusta al hueco entre la flecha y el velocímetro.
        float from = x0 + 211 * scale + (131 * scale + 5) * .5f + 9, to = cx - 86;
        // El aviso largo usa todo el hueco para no encoger la letra.
        // Si no cabe a su tamaño, sube encima del velocímetro en lugar de encoger.
        const bool above = pinned && to - from < 232;
        float wide = above ? 232.f : std::min(pinned ? 232.f : 170.f, to - from);
        // Con los mandos invertidos queda al otro lado del velocímetro, de nuevo junto a las flechas.
        float statusX = above ? cx : side(std::max(to - 4 - wide * .5f, from + wide * .5f));
        const float statusY = bottom - (above ? 67 : 13);
        round(statusX, statusY, wide, 49, 14, night, 218);
        label(statusX, statusY - (progress > .002f ? 7 : 1), tag, 24, col, wide - 12);
        if (progress > .002f) {
            float bar = wide - 24;
            round(statusX - bar * .5f * (1 - progress), bottom + 3, bar * progress, 7, 3, col);
        }
    }
    if (run.alert || run.honk) {
        // Sobre una pastilla, como el aviso de vuelta, para que se lea contra el cielo.
        round(cx, notice, 262, 70, 23, night, 214);
        // Con la bocina lista, el aviso cambia cuando tocarla ya sirve.
        const bool now = run.incoming && driver.item == Horn && driver.take <= 0;
        label(cx, notice,
              !run.alert ? "¡Bocinazo!"
              : now      ? "¡Bocina ya!"
                         : "¡Tomate!",
              34, now ? cyan : lemon);
    }
    if (run.flash > 0)
        rect(s.w * .5f, s.h * .5f, s.w, s.h, 0xff7339, int(420 * run.flash));
    float tick = run.start > 0 ? run.start : g.resumeTime;
    if (tick > 0 || run.timer < .702f) {
        float n = tick <= 0 ? 0 : std::min(3.f, ceilf(tick));
        float y = cy - 87;
        round(cx, y, 215, 113, 36, night, 191);
        if (n)
            label(cx, y, number(int(n)), 91, lemon);
        else
            label(cx, y, "¡YA!", 67, cyan);
        if (run.start > 0) {
            for (int j = 0; j < 3; j++) {
                disk(cx + 53 * (j - 1), y + 88, 19, night, 219);
                disk(cx + 53 * (j - 1), y + 88, 14, (3 - n) >= j ? redCoral : slate);
            }
        }
    } else if (run.lapMsg > 0 && !run.alert && !run.honk) {
        round(cx, notice, 335, 70, 23, night, 202);
        label(cx, notice, driver.lap == 2 ? "¡Última vuelta!" : "¡Vuelta 2!", 34, lemon);
    }
}
void Paint::learn() {
    rect(s.w * .5f, s.h * .5f, s.w, s.h, night, 149);
    float ww = std::min(w - 100, 844.f);
    panel(cx, cy, ww, 512);
    const char* title[] = {"Gira y frena", "Derrapa para ganar turbo", "Usa los objetos"};
    // Las flechas cambian de lado con los mandos invertidos. El objeto no se mueve.
    const char* l1[] = {p.aid ? (p.mirror ? "Gira con las flechas de la derecha en cada curva."
                                          : "Gira con las flechas de la izquierda en cada curva.")
                              : (p.mirror ? "Dirige el kart con las flechas de la derecha."
                                          : "Dirige el kart con las flechas de la izquierda."),
                        "Mantén Derrape al girar en una curva.",
                        "Pasa por una caja y toca el objeto de la derecha."};
    const char* l2[] = {p.aid ? (p.automatic ? "Si no giras, pierdes velocidad. Mantén Freno para parar."
                                             : "Si no giras, pierdes velocidad. Gas acelera y Freno para.")
                        : p.automatic ? "El kart acelera solo. Mantén Freno para parar."
                                      : "Mantén Gas para acelerar y Freno para parar.",
                        "Cuando aparezca «¡Suelta!», levanta el dedo.", "En contrarreloj no hay objetos."};
    // Quien llega con teclado o mando lee qué tecla hace cada cosa, no dónde tocar.
    const char* k1[] = {p.aid ? "Gira en cada curva con las flechas o la cruceta."
                              : "Dirige el kart con las flechas o la cruceta.",
                        "Mantén Espacio, X o R1 al girar en una curva.",
                        p.automatic ? "Pasa por una caja y pulsa Intro, A o Y."
                                    : "Pasa por una caja y pulsa Intro, Y o L1."};
    const char* k2[] = {p.automatic ? (p.aid ? "Si no giras, pierdes velocidad. Freno: flecha abajo o B."
                                             : "El kart acelera solo. Freno: flecha abajo o B.")
                        : p.aid     ? "Si no giras, pierdes velocidad. Gas: arriba o A. Freno: abajo o B."
                                    : "Gas: flecha arriba o A. Freno: flecha abajo o B.",
                        "Cuando aparezca «¡Suelta!», suelta el botón.",
                        "Pausa: Escape o Start. En contrarreloj no hay objetos."};
    const bool byKeys = g.keyFocus;
    int j = std::min(2, g.lesson);
    label(cx, cy - 186, title[j], 42, white, ww - 68);
    if (!j) {
        // El dibujo enseña cada mando en el lado en el que está en carrera.
        const float flip = p.mirror ? -1 : 1;
        // Con el acelerador manual se enseña también Gas, por fuera del freno como en carrera.
        const bool gas = !p.automatic;
        for (int i = 0; i < 2; i++) {
            const float x = cx - flip * (gas ? 140 : 83.5f) + (i - .5f) * 103;
            round(x, cy - 77, 93, 85, 19, slate);
            arrow(x, cy - 77, i ? PI * .5f : -PI * .5f, 31, white);
        }
        const float brake = cx + flip * (gas ? 66 : 117), pedal = gas ? 104 : 112;
        round(brake, cy - 77, pedal, 85, 17, deepCoral);
        label(brake, cy - 77, "FRENO", 23, white);
        if (gas) {
            round(cx + flip * 181, cy - 77, pedal, 85, 17, mint);
            label(cx + flip * 181, cy - 77, "GAS", 23, navy);
        }
    } else if (j == 1) {
        round(cx - 77, cy - 77, 189, 76, 21, lemon);
        label(cx - 77, cy - 77, "DERRAPE", 27, navy);
        for (int k = 0; k < 3; k++)
            arrow(cx + 55 + k * 47, cy - 77, PI * .5f, 42, k == 2 ? cyan : mint);
    } else
        for (int k = 0; k < 6; k++) {
            const char* effects[] = {"Acelera un rato",     "Para un golpe",    "Va a por un rival",
                                     "Trampa detrás de ti", "Golpea alrededor", "Te acerca a otros"};
            // La primera columna lleva el nombre más largo.
            const float column = (ww - 40) / 3, x = cx + (k % 3 - 1.5f) * column + (k % 3 ? 10 : -8),
                        y = cy - 119 + k / 3 * 74;
            badge(Item(k + 1), x + 34, y, 29);
            label(x + 72, y - 13, itemNames[k + 1], 25, white, column - 80, 0);
            label(x + 72, y + 15, effects[k], 21, soft, column - 80, 0);
        }
    label(cx, cy + 24, (byKeys ? k1 : l1)[j], 29, white, ww - 66);
    label(cx, cy + 71, (byKeys ? k2 : l2)[j], 27, cyan, ww - 69);
    for (int k = 0; k < 3; k++)
        disk(cx + 22 * (k - 1), cy + 119, 6, j == k ? lemon : dim);
    // En el último paso ya no queda nada que saltar: el botón deshace un paso.
    button(j == 2 ? Act::Back : Act::Skip, cx - 148, cy + 184, 222, 64, j == 2 ? "Anterior" : "Saltar", false,
           0, 26);
    button(Act::Next, cx + 120, cy + 184, 277, 64,
           j == 2 ? (g.fromRace ? "¡A correr!" : "Listo") : "Siguiente", true, 0, 28);
}
} // namespace kart::hud
