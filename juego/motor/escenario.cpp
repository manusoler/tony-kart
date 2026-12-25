#include "escenario.h"
namespace kart {
namespace {
constexpr Color nightBlue = 0x203254, ivory = 0xfff9df, cherry = 0xec3946;
void banner(Mesh& m, const Track& t) {
    float w = t.half + 1;
    auto c = routes[t.id].accent;
    for (float side : {-1.f, 1.f}) {
        m.roundBox({side * w, 2.38f, 0}, {.58f, 5.19f, .89f}, .12f, nightBlue);
        m.roundBox({side * w, 1, 0}, {1.31f, 2, 1.34f}, .13f, c, Pintura);
        for (int i = 0; i < 5; i++)
            m.box({side * w, 2.26f + i * .41f, .47f}, {.4f, .22f, .025f}, i % 2 ? white : c, Luz);
        m.rod({side * w, 3.54f, 0}, {side * (w - 1.42f), 5.31f, 0}, .142f, .123f, c, 8, Pintura);
        m.cylinder({side * w, 5.74f, 0}, .083f, 2.34f, nightBlue, 7);
        m.face({side * (w + .751f), 6.36f, 0}, 1.5f, .937f, white);
        m.face({side * (w + .751f), 6.36f, .019f}, 1.51f, .196f, cherry);
        m.face({side * (w + .26f), 6.36f, .023f}, .174f, .952f, cherry);
    }
    // El arco se ve desde abajo al pasar: lleva fondo.
    m.roundBox({0, 5.213f, 0}, {w * 2 + .727f, 1.366f, 1.06f}, .22f, nightBlue, Mate, 1, true);
    m.box({0, 4.599f, .494f}, {w * 2, .087f, .12f}, 0x43f9e3, Luz);
    m.box({0, 5.807f, .494f}, {w * 2, .104f, .12f}, c, Luz);
    for (float side : {-1.f, 1.f})
        for (int j = 0; j < 9; j++)
            for (int k = 0; k < 3; k++) {
                if ((j + k) % 2 == 0)
                    m.face({side * (w - .252f - .308f * j), 4.918f + .308f * k, .544f}, .308f, .308f, ivory,
                           Luz);
            }
    m.label({0, 5.23f, .547f}, "TONY  KART", .743f, 7.44f, white);
    for (float side : {-1.f, 1.f})
        star3(m, {side * 3.881f, 5.23f, .581f}, .415f, 0xffd323);
}
void arrow(Mesh& m, Color color) {
    for (float side : {-1.f, 1.f})
        m.quad({0, 0, -.741f}, {1.43f * side, 0, .066f}, {1.43f * side, 0, .672f}, {0, 0, -.121f}, color,
               Luz);
}
void feature(Mesh& m, const Track& t, Feature f, bool jump) {
    float left = f.d - f.half, right = f.d + f.half;
    float height = jump ? 1.02f : 0;
    Color col = jump ? 0xff7c1e : 0x11c6dd;
    for (int i = 0; i < 6; i++) {
        float s = f.s - 6 + i;
        auto a = t.get(s), b = t.get(s + 1);
        float y = .051f + i * height / 6, h = y + height / 6;
        m.quad(a.pos(left, y), a.pos(right, y), b.pos(right, h), b.pos(left, h), i % 2 ? tint(col, .9f) : col,
               Luz);
        for (float side : {-1.f, 1.f}) {
            float d = f.d + f.half * side, e = d - side * .205f;
            m.quad(a.pos(d, y + .009f), a.pos(e, y + .009f), b.pos(e, h + .009f), b.pos(d, h + .009f),
                   0xffec6b, Luz);
            if (jump)
                m.quad(a.pos(d), a.pos(d, y), b.pos(d, h), b.pos(d), nightBlue);
        }
    }
    if (jump) {
        auto a = t.get(f.s);
        m.quad(a.pos(left), a.pos(left, 1.08f), a.pos(right, 1.08f), a.pos(right), nightBlue);
    }
    for (int i = 1; i <= 5; i += 2) {
        float s = f.s - 6 + i;
        m.pose = t.get(s).frame(f.d, .098f + i * height / 6).pitch(atanf(height / 6));
        arrow(m, white);
    }
    m.pose = {};
}
void chevron(Mesh& m, int direction) {
    m.box({0, .94f, 0}, {.079f, 1.87f, .1f}, nightBlue);
    m.roundBox({0, 1.546f, 0}, {1.64f, 1.13f, .153f}, .062f, nightBlue);
    for (float side : {-1.f, 1.f}) {
        m.quad({direction * .661f, 1.546f, .084f}, {direction * .118f, 1.546f + side * .473f, .084f},
               {direction * -.521f, 1.546f + side * .473f, .084f}, {direction * .029f, 1.546f, .084f},
               0xffdf36, Luz);
    }
}
void road(Scene& s, const Track& t) {
    int n = int(t.length);
    Color color = t.id == 3 ? 0xff4b9d : cherry;
    Color rock = t.id >= 4 ? 0xbb8665 : 0x938780;
    Color asphalt = t.id == 7 ? 0x846e69 : t.id == 5 ? 0x957e78 : t.id == 3 ? 0x515274 : 0x58637c;
    for (int start = 0; start < n; start += 40) {
        auto& m = s.piece(t.get(start + 20).p.flat(), 46);
        for (int i = start; i < std::min(n, start + 40); i++) {
            auto a = t.get(i), b = t.get(i + 1);
            auto band = [&](float x, float u, float p, float q, float y, Color c, Material kind = Mate) {
                m.quad(a.pos(x, y), a.pos(u, y), b.pos(q, y), b.pos(p, y), c, kind);
            };
            auto line = [&](float l, float r, float y, Color c) { band(l, r, l, r, y, c, Luz); };
            auto sidewall = [&](float x, float z, float y, float h, Color c) {
                m.quadGrad(a.pos(x, y), a.pos(x, h), b.pos(z, h), b.pos(z, y), tint(c, .73f), c, c,
                           tint(c, .73f));
            };
            float al = t.width(i, -1), ar = t.width(i, 1), bl = t.width(i + 1, -1), br = t.width(i + 1, 1);
            band(-al, ar, -bl, br, 0, asphalt, Asfalto);
            bool branch = t.shortcut.bump(i) > .03f;
            for (float side : {-1.f, 1.f}) {
                float da = side * (side > 0 ? ar : al), db = side * (side > 0 ? br : bl);
                bool inner = branch && side * t.shortcut.side > 0;
                Color curb = inner ? 0x00d7c2 : color;
                band(da - .44f, da + .44f, db - .44f, db + .44f, .013f, i % 6 < 3 ? curb : ivory, Luz);
                float wa = da - side * .83f, wb = db - side * .83f;
                band(wa, wa + .117f, wb, wb + .117f, .018f, ivory, Luz);
                float ta = da + side * .32f, tb = db + side * .32f;
                float sa = da + side * 3.712f, sb = db + side * 3.712f;
                if (side > 0)
                    band(ta, sa, tb, sb, .002f, 0xe3c7a6, Baldosa);
                else
                    band(sa, ta, sb, tb, .002f, 0xe3c7a6, Baldosa);
                sidewall(sa, sb, -a.p.y - 4, .004f, rock);
                sidewall(da, db, -1.7f, -.015f, rock);
                float h = t.id == 2 ? .39f : t.id >= 5 ? .49f : .36f;
                Color wall = i % 12 < 6 ? nightBlue : 0xf9f3dc;
                if (t.id == 7 || t.id == 5)
                    wall = i % 8 < 4 ? 0xc68a56 : 0xe9bc81;
                sidewall(ta, tb, .012f, h, wall);
                band(ta - .093f, ta + .093f, tb - .093f, tb + .093f, h + .01f, i % 12 < 6 ? curb : white,
                     Luz);
                if (fabsf(a.curve) > .013f && a.curve * side < 0 && i % 7 == 0) {
                    m.pose = Pose{a.pos(da + side * 1.03f)}.yaw(a.yaw - side * .55f);
                    chevron(m, a.curve < 0 ? -1 : 1);
                    m.pose = {};
                }
                if (inner && t.shortcut.divider(i + .5f)) {
                    float off = side * t.half;
                    sidewall(off - .21f, off - .21f, .01f, .578f, i % 4 < 2 ? nightBlue : 0xffa023);
                    sidewall(off + .21f, off + .21f, .01f, .578f, i % 4 < 2 ? nightBlue : 0xffa023);
                    line(off - .21f, off + .21f, .58f, 0xffedb5);
                    if (i % 5 == 0)
                        m.cylinder(a.pos(off, .46f), .248f, .934f, 0x04dfcc, 7, Luz);
                }
            }
            if (i % 10 < 4 && i > 8 && i < n - 23)
                line(-.074f, .074f, .024f, 0xd4dce4);
            if (i < 2) {
                int blocks = 20;
                for (int j = 0; j < blocks; j++) {
                    float w = (t.half - .54f) * 2 / blocks;
                    line((j - 10) * w, (j - 9) * w, .027f, (i + j) % 2 ? white : nightBlue);
                }
            }
        }
    }
    auto& m = s.piece(t.get(0).p.flat(), 37);
    m.pose = t.get(0).frame();
    banner(m, t);
    for (int j = 0; j < 8; j++) {
        m.pose = t.get(-2.6f - 4.85f * (j / 2) - 1.04f * (j % 2)).frame(j % 2 ? 2.08f : -2.08f, .034f);
        m.ground({0, 0, -1.67f}, 2.79f, .129f, white, Luz);
        for (float side : {-1.f, 1.f})
            m.ground({side * 1.332f, 0, -1.254f}, .126f, .944f, white, Luz);
    }
    m.pose = {};
    for (auto f : t.pads)
        feature(s.piece(t.get(f.s).p.flat(), 22), t, f, false);
    for (auto f : t.jumps)
        feature(s.piece(t.get(f.s).p.flat(), 22), t, f, true);
    auto& sign = s.piece(t.get(t.shortcut.center - 55).p.flat(), 28);
    float side = t.shortcut.side;
    auto p = t.get(t.shortcut.center - shortcutSign);
    sign.pose = Pose{p.pos(side * (t.half + 2.19f))}.yaw(p.yaw + .48f * side);
    sign.box({0, 1, 0}, {.12f, 2, .14f}, nightBlue);
    sign.roundBox({0, 2.28f, 0}, {3.829f, 1.097f, .185f}, .09f, 0x057a76);
    sign.label({0, 2.27f, .096f}, side > 0 ? "ATAJO >" : "< ATAJO", .579f, 3.65f, white);
}
} // namespace
void Scene::create(const Track& track) {
    scenes.clear();
    id = track.id;
    theme = routes[id].dusk;
    road(*this, track);
    city(*this, track);
}
} // namespace kart
