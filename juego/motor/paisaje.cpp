#include "ciudad.h"
namespace kart::city3d {
namespace {
bool water(int id, V p) {
    switch (id) {
        case 0:
            return p.z > 148 || (p.x > 207 && p.z > 24);
        case 1:
            return p.z > 100;
        case 2:
            return p.z > -14 && p.x > -132;
        case 6:
            return p.z > 133;
        default:
            return p.z > 212;
    }
}
} // namespace
void Town::hills() {
    // La orilla hacia el sur se abre al mar. El macizo de la sierra cierra el horizonte al norte.
    auto& horizon = land.piece();
    horizon.ground({0, -.52f, 0}, 1230, 1230, 0x04bdda, Mar);
    for (int i = 0; i < 32; i++) {
        float angle = -1.874f + i * .119f;
        V3 p = at(fwd(angle) * rnd.range(330, 402), -13);
        float h = rnd.range(56, 121) * (1.08f - fabsf(angle) * .287f);
        horizon.rod(p, p + Y * h, rnd.range(62, 115), rnd.range(3, 25), i % 2 ? 0xa38d82 : 0xbba48c, 7,
                    Lejano);
        for (int k = 0; k < 4; k++) {
            V3 q = p + V3{rnd.range(-60, 60), 5, 64};
            horizon.rod(q, q + Y * rnd.range(26, 53), 62, 4, 0xc79978, 6, Lejano);
        }
    }
    for (int i = 0; i < 24; i++) {
        float a = TAU * i / 24;
        V3 p = at(fwd(a) * rnd.range(274, 396), rnd.range(57, 108));
        for (int j = 0; j < 5; j++) {
            float r = rnd.range(9, 24);
            horizon.ball(p + at(fwd(a).right() * (j - 2) * 18, rnd.range(-1, 4)), {r * 1.52f, r * .626f, r},
                         white, 7, 4, Nube);
        }
    }
    constexpr int grid = 80;
    constexpr float step = 6;
    auto vertex = [&](int i, int j) {
        V p{(i - grid * .5f) * step, (j - grid * .5f) * step};
        float dist;
        auto near = nearest(p, &dist);
        float d = smooth((dist - 10) / 29);
        float height = near.p.y - .29f;
        if (id <= 2)
            height = std::min(height, 22.f * (1 - smooth((p.z - 105) / 60)));
        if (water(id, p))
            height = -2;
        else if (id == 0 && p.z > 122)
            height = 1 - (p.z - 122) * .053f;
        else if (id >= 6 || id == 2)
            height -= d * (1.71f + .65f * sinf(p.x * .081f) + .52f * cosf(p.z * .173f));
        return at(p, height);
    };
    vector<V3> row(grid + 1);
    for (int i = 0; i <= grid; ++i)
        row[i] = vertex(i, 0);
    auto& floor = land.piece({0, 0}, 311);
    for (int j = 1; j <= grid; j++) {
        V3 a = vertex(0, j);
        for (int i = 1; i <= grid; i++) {
            V3 b = vertex(i, j);
            Color col = id == 3 ? 0x589970 : id == 7 ? 0xc79964 : id > 3 ? 0xd7b58d : 0xe9ca96;
            Material kind = id == 3 ? Hierba : Arena;
            if (id == 4 && a.z < -98 && a.z > -165 && a.x >= -74 && a.x <= 41) {
                kind = Baldosa;
                col = 0xffdcaf;
            }
            if (id == 0 && a.z > 118)
                col = 0xdaac77;
            if (a.y >= -.54f || b.y >= -.54f || row[i].y >= -.54f || row[i - 1].y >= -.54f) {
                floor.tri(a, b, row[i], col, kind);
                floor.tri(a, row[i], row[i - 1], col, kind);
            }
            row[i - 1] = a;
            a = b;
        }
        row[grid] = a;
    }
    // Volúmenes lejanos. Las calles próximas tienen fachadas completas.
    for (int k = 0; k < 105; k++) {
        V p{rnd.range(-247, 246), rnd.range(-231, -93)};
        if (id >= 6 || !open(p, 18) || (id == 4 && p.z > -163 && p.x > -75 && p.x < 51))
            continue;
        float h = rnd.range(8, 24);
        Color shades[] = {0xfffbdb, 0xd59776, 0xe3c6ae, 0xeab890, 0xffcf98};
        floor.box(at(p, h * .5f), {rnd.range(10, 22), h + 9, rnd.range(10, 22)}, shades[k % 5], Mate, .74f,
                  false);
    }
    if (id == 7 || id == 6 || id == 2) {
        for (int i = 0; i < 63; i++) {
            V p{rnd.range(-264, 240), rnd.range(-221, 72)};
            if ((id == 2 && p.x > -80) || !open(p, 18))
                continue;
            float radius = rnd.range(19, 39);
            float h = nearest(p).p.y + rnd.range(5, 17);
            floor.rod(at(p, -4), at(p, h), radius, .27f * radius, i % 2 ? 0xcd9166 : 0xdbac7f, 7, Roca);
        }
    }
}
void Town::streets() {
    Color beach[] = {0xfff8d7, 0xf2bc82, 0xe7e6cb, 0xea9369, 0xc9e3ea, 0xffeed9};
    Color chanca[] = {0x168fd1, 0xe96137, 0xf6ebe1, 0x21b4ac, 0xeaa332, 0xfaf5e9, 0xe86a7a};
    Color center[] = {0xf4cb99, 0xf6d8b7, 0xf1a58d, 0xffebce, 0x97c6b6, 0xe7c477};
    for (float side : {-1.f, 1.f}) {
        for (int j = 0; j < int(t.length); j += id == 6 ? 10 : 14) {
            auto a = t.get(j);
            float off = (id >= 4 ? 16.8f : 20.9f) + rnd.range(-.8f, 3.8f);
            V3 p = a.pos(side * off);
            float w = rnd.range(9.2f, 14.6f), depth = 9.7f, h = rnd.range(8.9f, 16.9f);
            if (id == 6) {
                w = rnd.range(5.5f, 9.3f);
                depth = 7.1f;
                h = rnd.range(4.1f, 8.16f);
            }
            if (id < 2)
                h = rnd.range(14.5f, 26);
            float radius = .499f * sqrtf(sq(w) + sq(depth));
            if (water(id, p.flat()) || !open(p.flat(), radius - .6f))
                continue;
            if ((id == 7 && p.z > 71 && p.z < 127 && p.x < 114 && p.x > -39) ||
                (id == 3 && p.x < 126 && p.z > 23 && p.z < 105 && p.x > -51) ||
                (id == 4 && p.z < -92 && p.z > -162 && p.x > -79 && p.x < 54) ||
                (id == 6 && p.z > 77 && p.z < 115 && p.x > 3 && p.x < 105) ||
                (id == 4 && p.x > 50 && p.z > 115))
                continue;
            if ((id == 1 && p.x > 8 && p.x < 135 && p.z < -86 && p.z > -129) || (id == 0 && p.z > 118) ||
                (id == 1 && p.z > 81) || (id == 2 && p.z > -43) || (id == 6 && p.z > 119))
                continue;
            if ((id == 3 && rnd.pick(4)) || (id == 2 && p.x < -87) || (id == 7 && p.z < 70))
                continue;
            auto& m = atSite(p, radius, a.yaw / DEG + (side > 0 ? 90.f : -90.f));
            bool old = id == 4 || id == 5;
            Color col = id == 6   ? chanca[rnd.pick(7)]
                        : id == 7 ? cream
                        : old     ? center[rnd.pick(6)]
                                  : beach[rnd.pick(6)];
            house(m, w, h, depth, col, old ? 1 : id >= 6 ? 2 : 0, j / 6);
        }
    }
    // En primer término los árboles, farolas, público y banderolas quedan detrás del quitamiedos.
    for (int start = 0; start < int(t.length); start += 40) {
        auto& m = land.piece(t.get(start + 20).p.flat(), 38);
        for (int j = start + 5; j < start + 40 && j < t.length; j += 10) {
            auto a = t.get(j);
            for (float side : {-1.f, 1.f}) {
                bool sign = false;
                for (auto v : places[id])
                    // Sin mobiliario justo antes del rótulo, que lo taparía desde la trazada.
                    sign |= v.side == side && v.s - j > -4.7f && v.s - j < 14;
                // Lo mismo ante el cartel del atajo.
                const float board = t.shortcut.center - shortcutSign - j;
                sign |= t.shortcut.side == side && board > -4.7f && board < 14;
                if (sign)
                    continue;
                if (t.shortcut.bump(j) > .18f && side * t.shortcut.side > 0)
                    continue;
                V3 p = a.pos(side * (t.half + 2.287f));
                if (fabsf(a.curve) > .046f && a.curve * side > 0)
                    continue;
                m.pose = Pose{p}.yaw(a.yaw + (side > 0 ? PI * .5f : -PI * .5f));
                int pos = (j + (side > 0 ? 10 : 0)) % 40;
                if (pos == 5 && id != 7)
                    lamp(m, {}, id == 3, id >= 4);
                else if (pos == 15 || ((id == 0 || id == 7) && pos == 35)) {
                    if (id == 6 || id == 7) {
                        if (j % 3 == 0)
                            cypress(m, {}, rnd.range(4, 8));
                        else
                            agave(m, {0, .2f, 0}, 1.42f, !((j / 10) % 4));
                    } else if (id == 5 && rnd.pick(2))
                        cypress(m, {}, 6.79f);
                    else {
                        const float tall = rnd.range(4.88f, 8.29f);
                        // Una taparía el letrero de El Zapillo desde la parrilla y otra, el de la
                        // estación en la presentación de Cable Inglés.
                        if ((id != 0 || j != 15) && (id != 1 || j != 535))
                            palm(m, tall, j);
                    }
                } else if (j % 7 == 0 || j < 47 || j > t.length - 42) {
                    for (int i = -2; i <= 2; ++i) {
                        Color c = drivers[(j + i + 3) % 8].suit;
                        float x = i * .819f, h = rnd.range(.87f, 1.22f);
                        m.rod({x, 0, 0}, {x, h, 0}, .192f, .265f, c, 6);
                        m.ball({x, h + .29f, 0}, {.29f, .31f, .29f}, i % 2 ? 0xcd845a : 0xfab875, 7, 4);
                        m.ball({x, h + .456f, -.046f}, {.32f, .212f, .315f}, i % 2 ? iron : wood, 7, 4);
                        for (float k : {-1.f, 1.f}) {
                            m.rod({x + k * .184f, h - .122f, 0}, {x + .367f * k, h + .237f, .12f}, .097f,
                                  .071f, c, 6);
                            m.ball({x + k * .115f, h + .265f, .267f}, {.041f, .053f, .031f}, iron, 5, 3);
                        }
                    }
                    flag(m, {2.64f, 0, 0}, 3.28f, routes[id].accent);
                } else if (j % 3 == 0) {
                    m.roundBox({0, .186f, 0}, {2.5f, .416f, .922f}, .116f, cream);
                    m.ball({0, .518f, 0}, {1.17f, .371f, .473f}, 0x33a767, 8, 4);
                    for (int k = -3; k <= 3; k++)
                        m.ball({k * .291f, .764f, .189f}, {.161f, .12f, .164f}, k % 2 ? 0xff4275 : 0xffe042,
                               6, 3, Luz);
                } else if (pos == 35) {
                    flag(m, {}, 3.752f, j % 2 ? 0xffbb33 : 0xff6452);
                }
            }
        }
        m.pose = {};
    }
    // Rótulos esmaltados con la figura del Indalo y una banda del color de la pista.
    for (auto place : places[id]) {
        auto a = t.get(place.s);
        auto& m = land.piece(a.p.flat(), 19);
        float side = place.side;
        m.pose = Pose{a.pos(side * (t.width(place.s, side) + 3.42f))}.yaw(a.yaw + side * .62f);
        for (float x : {-1.6f, 1.6f})
            m.cylinder({x, .92f, 0}, .072f, 2.426f, iron, 7);
        m.roundBox({0, 2.39f, 0}, {5.784f, 1.43f, .162f}, .062f, cream);
        m.face({0, 2.39f, .091f}, 5.62f, 1.287f, 0x0b3259, Luz);
        m.face({0, 1.864f, .099f}, 5.61f, .217f, routes[id].accent, Luz);
        m.label({.422f, 2.464f, .129f}, place.name, .629f, 4.41f, white);
        emblem(m, {-2.249f, 2.484f, .173f}, .688f, 0xffd340);
    }
}
} // namespace kart::city3d
namespace kart {
void city(Scene& s, const Track& t) {
    city3d::Town town(s, t);
    if (t.id < 4)
        town.docks();
    else
        town.oldTown();
    town.hills();
    town.streets();
}
} // namespace kart
