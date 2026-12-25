#pragma once
#include "juego.h"
namespace kart::hud {
constexpr Color navy = 0x102545, night = 0x071734, blue = 0x116cdd, sky = 0x37b9ff, cyan = 0x4af9e6,
                lemon = 0xffdb36, orange = 0xff8a15, mint = 0x12d59a, slate = 0x294975, dim = 0x5d82b3,
                ice = 0xe6f8ff, soft = 0xaac7e6, redCoral = 0xf84a48, deepCoral = 0xd81f36;
class Paint {
  public:
    Game& g;
    Canvas& out;
    Screen s;
    float cx, cy, w, l, r, t, b;
    Profile& p;
    Paint(Game& a)
        : g(a), out(a.ui), s(a.screen), cx((s.L + s.R) * .5f), cy((s.T + s.B) * .5f),
          w(std::min(1490.f, s.R - s.L)), l(cx - w * .5f), r(cx + w * .5f), t(cy - 360), b(cy + 360),
          p(a.profile) {}
#include "pincel.inc"
    void label(float x, float y, const string& name, float size, Color c, float max = 2000,
               float align = .5f) {
        text(x, y, name.c_str(), size, c, max, 255, align);
    }
    // Tiempos y velocidad, con cifras de ancho fijo.
    void digits(float x, float y, const string& name, float size, Color c, float max = 2000) {
        text(x, y, name.c_str(), size, c, max, 255, .5f, true);
    }
    void bold(float x, float y, const string& name, float size, Color c, float max = 2000) {
        text(x, y + 3, name.c_str(), size, night, max, 225);
        label(x, y, name, size, c, max);
    }
    void hot(Act a, float x, float y, float w, float h, int v = 0) {
        g.buttons.push_back({a, v, {x, y}, {w * .5f, h * .5f}});
    }
    bool pressed(Act a, int v = 0) const {
        for (auto& f : g.fingers)
            if (f.which == a && f.arg == v)
                return true;
        return false;
    }
    void panel(float x, float y, float width, float height, float radius = 28, int alpha = 243);
    void button(Act a, float x, float y, float width, float height, const string& name, bool gold = false,
                int v = 0, float size = 31);
    void chip(Act a, float x, float y, float width, float height, const string& name, bool selected,
              int v = 0, float size = 25);
    void circle(Act a, float x, float y, float rad);
    void icon(Act a, float x, float y, float size, Color c);
    void portrait(int id, float x, float y, float size);
    void cup(float x, float y, float rad, Color c);
    void flag(float x, float y, float rad);
    void watch(float x, float y, float rad);
    void header(const string& title, bool garage = false);
    void segment(Act a, float x, float y, float width, const char* const names[], int current, int count = 3);
    void map(const Track& track, float x, float y, float width, float height, bool drivers);
    void badge(Item it, float x, float y, float radius);
    void home();
    void intro();
    void modes();
    void pick(bool cup);
    void garage();
    void settings();
    void records();
    void learn();
    void race();
    void pause();
    void finish();
    void standings();
    void confirm();
};
} // namespace kart::hud
