#include "interfaz.h"
namespace kart::hud {
void Paint::panel(float x, float y, float width, float height, float radius, int alpha) {
    round(x, y + 6, width + 6, height + 5, radius + 4, night, 118);
    round(x, y, width + 4, height + 4, radius + 2, 0x679ccc, 198);
    round(x, y, width, height, radius, 0x1d3d67, alpha, navy);
}
void Paint::button(Act a, float x, float y, float width, float height, const string& name, bool gold, int v,
                   float size) {
    // La zona activa mide al menos 84 unidades de alto, unos 42 dp en un teléfono pequeño.
    hot(a, x, y, width, std::max(height, 84.f), v);
    float rad = std::min(height * .41f, 31.f);
    float yy = y + (pressed(a, v) ? 4 : 0);
    round(x, y + 6, width + 4, height + 3, rad + 3, night, 187);
    round(x, y + 4, width, height + 1, rad, gold ? 0xcf680a : 0x74a7c7);
    round(x, yy - 2, width, height, rad, gold ? 0xfff472 : white, 255, gold ? 0xffad15 : 0xbce7ff);
    round(x, yy - 3, width - 6, height - 6, rad - 2, gold ? 0xffe850 : 0xf9fcff, 255,
          gold ? 0xffaf19 : 0xc2e9ff);
    label(x, yy - 1, name, size, navy, width - 23);
}
void Paint::chip(Act a, float x, float y, float width, float height, const string& name, bool selected, int v,
                 float size) {
    hot(a, x, y, width, height, v);
    round(x, y, width, height, 15,
          selected        ? cyan
          : pressed(a, v) ? blue
                          : slate,
          255, selected ? 0x2ad5c8 : 0x6f93c4);
    label(x, y, name, size, selected ? night : white, width - 12);
}
void Paint::portrait(int id, float x, float y, float size) {
    float u = .25f * (id % 4) + 2, v = .25f * (id / 4);
    float d = size * .5f;
    quad(point({x - d, y - d}, white, 255, u, v + .25f),
         point({x + d, y - d}, white, 255, u + .25f, v + .25f),
         point({x + d, y + d}, white, 255, u + .25f, v), point({x - d, y + d}, white, 255, u, v));
}
void Paint::cup(float x, float y, float rad, Color c) {
    Color low = tint(c, .73f);
    for (float side : {-1.f, 1.f})
        arc(x + side * rad * .55f, y - .366f * rad, rad * .349f, rad * .162f, 0, TAU, low);
    round(x, y - .354f * rad, 1.176f * rad, 1.122f * rad, .46f * rad, c, 255, low);
    rect(x, y - .718f * rad, 1.176f * rad, .388f * rad, c);
    round(x, y - .908f * rad, rad * 1.382f, rad * .169f, .07f * rad, blend(c, white, .48f));
    rect(x, y + rad * .403f, rad * .278f, rad * .591f, c);
    round(x, y + .704f * rad, rad * .88f, rad * .245f, .086f * rad, low);
    round(x, y + .86f * rad, rad * 1.289f, rad * .253f, .087f * rad, c);
    star2(x, y - .393f * rad, .34f * rad, 0x975627);
}
void Paint::flag(float x, float y, float rad) {
    line({x - .644f * rad, y - .903f * rad}, {x - .644f * rad, y + rad * .886f}, .155f * rad, white);
    rect(x + .105f * rad, y - .272f * rad, 1.485f * rad, 1.118f * rad, night);
    for (int j = 0; j < 4; j++)
        for (int k = 0; k < 3; k++)
            if ((j + k) % 2 == 0)
                rect(x + (-.448f + .371f * j) * rad, y + (-.642f + .371f * k) * rad, .375f * rad, .375f * rad,
                     white);
}
void Paint::watch(float x, float y, float rad) {
    disk(x, y + .107f * rad, rad * .875f, cyan);
    disk(x, y + .107f * rad, rad * .688f, navy);
    line({x, y + .107f * rad}, {x + .361f * rad, y - .323f * rad}, rad * .131f, white);
    line({x, y + .107f * rad}, {x - .314f * rad, y - .045f * rad}, rad * .132f, white);
    rect(x, y - .862f * rad, .498f * rad, .229f * rad, cyan);
}
void Paint::icon(Act a, float x, float y, float z, Color c) {
    auto pt = [&](float u, float v) { return V{x + u * z, y + v * z}; };
    auto ln = [&](float u, float v, float u2, float v2, float h = .2f) {
        line(pt(u, v), pt(u2, v2), h * z, c);
    };
    switch (a) {
        case Act::Play:
            tri(pt(-.55f, -.89f), pt(.89f, 0), pt(-.55f, .89f), c);
            break;
        case Act::Back:
            ln(-.79f, 0, .79f, 0, .26f);
            ln(-.79f, 0, -.116f, -.643f, .26f);
            ln(-.79f, 0, -.116f, .643f, .26f);
            break;
        case Act::Pause:
            for (float i : {-1.f, 1.f})
                round(x + i * .359f * z, y, .421f * z, 1.512f * z, .128f * z, c);
            break;
        case Act::Mute:
            rect(x - z * .56f, y, z * .594f, z * .784f, c);
            tri(pt(-.67f, 0), pt(.04f, -.873f), pt(.04f, .873f), c);
            if (p.sound || p.music) {
                for (float r : {.481f, .813f})
                    arc(x, y, r * z, .153f * z, .68f, 2.447f, c);
            } else {
                ln(.36f, -.304f, .899f, .304f);
                ln(.36f, .304f, .899f, -.304f);
            }
            break;
        case Act::Options:
            for (int j = 0; j < 8; j++) {
                V d = fwd(TAU * j / 8);
                line(V{x, y} + d * (.66f * z), V{x, y} + d * (.871f * z), .292f * z, c);
            }
            arc(x, y, .536f * z, .389f * z, 0, TAU, c);
            break;
        case Act::Garage:
            round(x, y + .184f * z, 1.874f * z, .785f * z, .212f * z, c);
            ln(-.714f, -.084f, -.5f, -.637f);
            ln(.714f, -.084f, .5f, -.637f);
            ln(-.5f, -.637f, .5f, -.637f);
            for (float i : {-1.f, 1.f}) {
                disk(x + i * .62f * z, y + z * .194f, z * .146f, navy);
                round(x + i * .619f * z, y + .593f * z, z * .322f, z * .422f, .09f * z, c);
            }
            break;
        case Act::Learn:
            label(x, y, "?", 2.068f * z, c);
            break;
        case Act::Records:
            cup(x, y, z, lemon);
            break;
        default:
            break;
    }
}
void Paint::circle(Act a, float x, float y, float rad) {
    // La zona activa supera al dibujo para alcanzar unos 48 dp en un teléfono.
    hot(a, x, y, std::max(84.f, rad * 2.6f), std::max(84.f, rad * 2.6f));
    disk(x, y + 5, rad + 2, night, 129);
    disk(x, y, rad + 2, white);
    disk(x, y, rad, pressed(a) ? blue : navy, 246);
    icon(a, x, y, rad * .59f, white);
}
void Paint::header(const string& name, bool garageButton) {
    // En pantallas más altas que 16:9 la sombra llega hasta el borde superior real.
    const float shade = t + 59 - 143 * .5f;
    if (shade > 0)
        rect(s.w * .5f, shade * .5f, s.w, shade, night, 179);
    gradient(s.w * .5f, t + 59, s.w, 143, night, 179, 0);
    circle(Act::Back, l + 57, t + 54, 35);
    bold(cx, t + 53, name, 43, white, w - 395);
    if (garageButton)
        circle(Act::Garage, r - 57, t + 54, 35);
}
void Paint::segment(Act a, float x, float y, float width, const char* const names[], int current, int count) {
    for (int j = 0; j < count; j++) {
        float step = width / count;
        hot(a, x + (j - (count - 1) * .5f) * step, y, step, 84, j);
        chip(a, x + (j - (count - 1) * .5f) * step, y, step - 7, 53, names[j], current == j, j, 24);
    }
}
void Paint::home() {
    float x = l + w * .273f, k = std::min(1.13f, w / 1240.f);
    gradient(s.w * .235f, s.h * .5f, s.w * .7f, s.h, 0x062242, 160, 0, true);
    // Escudo del título, banda a cuadros y sol de Almería.
    float yy = cy - 142;
    float sunX = x + 177 * k, sunY = yy - 66 * k;
    for (int j = 0; j < 14; j++) {
        V dir = fwd(TAU * (j + .5f) / 14);
        line(V{sunX, sunY} + dir * (50 * k), V{sunX, sunY} + dir * (63 * k), 8 * k, lemon);
    }
    disk(sunX, sunY, 44 * k, lemon);
    for (int j = 0; j < 7; j++)
        for (int f = 0; f < 3; f++) {
            float u = x + (-209 + j * 22 - 5 * f) * k;
            rect(u, yy + (-84 + f * 22) * k, 22.3f * k, 22.3f * k, (j + f) % 2 ? white : night);
        }
    for (int pass = 0; pass < 4; pass++)
        for (int i = 0; i < 2; i++) {
            float width = (i ? 488 : 407) * k, h = width * (title[i].h / float(title[i].w));
            float dx = (i ? -11 : 15) * k;
            float y = yy + (i ? -18 : -112) * k;
            Color a = pass == 0 ? night : pass == 1 ? 0x0577ba : pass == 2 ? night : i ? 0xfffb84 : white;
            sprite(title[i + (pass == 3 ? 2 : 0)], x - width * .5f + dx - 11 * k,
                   y + (pass == 0   ? 15
                        : pass == 1 ? 9
                                    : 0) *
                           k,
                   width, h, a, pass == 3 ? (i ? 0xff9700 : 0xc1faff) : a, 255, 31 * k);
        }
    round(x, yy + 141 * k, 261 * k, 44 * k, 19 * k, deepCoral);
    label(x, yy + 141 * k, "A L M E R Í A", 26 * k, white, 231 * k);
    float primary = std::min(403.f, w * .32f);
    float y = cy + 101;
    button(Act::Play, x, y, primary, 91, "", true);
    icon(Act::Play, x - 85, y, 23, navy);
    label(x + 20, y, "Jugar", 53, navy, primary - 129);
    float gap = std::min(235.f, w * .203f);
    button(Act::Garage, x - gap * .5f, cy + 218, gap - 12, 70, "Garaje", false, 0, 30);
    button(Act::Records, x + gap * .5f, cy + 218, gap - 12, 70, "Trofeos", false, 0, 30);
    for (int i = 0; i < 3; i++)
        circle(i == 0 ? Act::Options : i == 1 ? Act::Mute : Act::Learn, r - 59 - i * 86, t + 57, 34);
}
void Paint::modes() {
    rect(s.w * .5f, s.h * .5f, s.w, s.h, night, 131);
    header("Elige el modo", true);
    float width = std::min(1188.f, w - 70);
    const char* desc[] = {"Elige circuito y compite", "Suma puntos en 4 carreras", "Mejora tu tiempo"};
    const char* sub[] = {"8 karts · 3 vueltas", "2 copas · 7 rivales", "Sin objetos · Con fantasma"};
    for (int j = 0; j < 3; j++) {
        float gap = width / 3, x = cx + (j - 1) * gap, ww = gap - 22;
        panel(x, cy + 21, ww, 399);
        Color c = j == 0 ? sky : j == 1 ? lemon : cyan;
        disk(x, cy - 66, 76, 0x0b2548);
        arc(x, cy - 66, 76, 5, 0, TAU, c);
        if (!j)
            flag(x, cy - 66, 47);
        else if (j == 1)
            cup(x, cy - 66, 49, lemon);
        else
            watch(x, cy - 66, 46);
        label(x, cy + 53, kart::modes[j], 38, white, ww - 25);
        label(x, cy + 107, desc[j], 24, c, ww - 25);
        label(x, cy + 151, sub[j], 23, soft, ww - 40);
        button(Act::PickMode, x, cy + 227, ww - 43, 67, "Elegir", !j, j);
        hot(Act::PickMode, x, cy + 30, ww, 411, j);
    }
}
} // namespace kart::hud
namespace kart {
void Game::layout() {
    ui.points.clear();
    buttons.clear();
    hud::Paint a(*this);
    switch (page) {
        case Page::Home:
            a.home();
            break;
        case Page::Modes:
            a.modes();
            break;
        case Page::Pick:
            a.pick(false);
            break;
        case Page::Cups:
            a.pick(true);
            break;
        case Page::Garage:
            a.garage();
            break;
        case Page::Options:
            a.settings();
            break;
        case Page::Records:
            a.records();
            break;
        case Page::Learn:
            a.learn();
            break;
        case Page::Intro:
            a.intro();
            break;
        case Page::Running:
            a.race();
            break;
        case Page::Pause:
            a.pause();
            break;
        case Page::Finish:
            a.finish();
            break;
        case Page::Standings:
            a.standings();
            break;
        default:
            a.confirm();
            break;
    }
    // Con teclado o mando, un marco señala el botón que recibirá «Aceptar».
    if (keyFocus && page != Page::Running) {
        if (!focused())
            focusDefault();
        if (const Button* b = focused()) {
            float w = b->half.x * 2 + 14, h = b->half.z * 2 + 14;
            // El marco de una pintura se ciñe a su círculo: la zona táctil llega hasta el rótulo.
            if (b->act == Act::Paint)
                w = h = std::min(w, 68.f);
            // En los selectores se ciñe a la pastilla para no pisar las vecinas.
            if (b->act == Act::Level || b->act == Act::Aid)
                w -= 7, h = std::min(h, 65.f);
            // Junto al borde superior el marco se estrecha para verse entero.
            h = std::min(h, 2 * (b->pos.z - a.s.T - 9));
            // Primero un cerco oscuro: el blanco solo se perdería sobre arena o botones claros.
            for (bool under : {true, false})
                for (float side : {-1.f, 1.f}) {
                    const float line = under ? 12 : 6;
                    a.rect(b->pos.x, b->pos.z + side * h * .5f, w + line, line, under ? hud::night : white);
                    a.rect(b->pos.x + side * w * .5f, b->pos.z, line, h + line, under ? hud::night : white);
                }
        }
    }
}
} // namespace kart
