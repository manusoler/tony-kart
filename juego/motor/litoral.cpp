#include "ciudad.h"
namespace kart::city3d {
void wharf(Mesh&);
void station(Mesh&);
void lighthouse(Mesh&, bool);
void auditorium(Mesh&);
void beach(Mesh&);
namespace {
void stadium(Mesh& m) {
    constexpr float rx = 50, rz = 42;
    for (int j = 0; j < 32; j++) {
        auto ring = [&](int k, float h, float scale) {
            auto d = fwd(TAU * k / 32);
            return V3{rx * d.x * scale, h, rz * d.z * scale};
        };
        Color c = j % 2 ? 0xef4437 : 0xfdf6e4;
        m.quad(ring(j, -4, .876f), ring(j + 1, -4, .876f), ring(j + 1, 13, 1), ring(j, 13, 1), c);
        m.quad(ring(j, 6, .943f), ring(j + 1, 6, .943f), ring(j + 1, 8, .968f), ring(j, 8, .968f), 0x173452,
               Cristal);
        m.quad(ring(j, 13, 1.05f), ring(j + 1, 13, 1.05f), ring(j + 1, 14, .686f), ring(j, 14, .686f), white);
        m.rod(ring(j, 0, .914f), ring(j, 13, 1.047f), .209f, .423f, cream, 6);
        if (j % 8 == 4) {
            V3 u = ring(j, 0, 1.091f);
            for (float x : {-1.f, 1.f})
                m.rod(u + X * (x * 1.738f), u + Y * 32 + X * x, .44f, .327f, iron, 6);
            m.box(u + Y * 32, {8.593f, 4.87f, 1.156f}, iron);
            for (int i = 0; i < 4; i++)
                for (int k = 0; k < 2; k++)
                    m.box(u + V3{(i - 1.5f) * 2, 31.119f + 1.891f * k, 0}, {1.73f, 1.588f, 1.31f}, 0xfffbc3,
                          Luz);
        }
    }
    // Por delante de los postes, que se inclinan hacia fuera.
    m.box({0, 9.786f, 43.4f}, {48, 4.882f, 1.523f}, 0x9d1c30);
    m.label({0, 9.93f, 44.194f}, "JUEGOS MEDITERRÁNEOS", 2.92f, 44, white);
}
void fairGate(Mesh& m) {
    constexpr Color gold = 0xffcf3c;
    for (float side : {-1.f, 1.f}) {
        m.box({side * 9.39f, 5.93f, 0}, {2.92f, 12.702f, 1.74f}, 0xa62860);
        for (float x : {-1.f, 1.f})
            m.box({side * 9.39f + .991f * x, 5.99f, .921f}, {.215f, 12.229f, .237f}, 0x28fff3, Luz);
        for (int i = 0; i < 9; i++)
            star3(m, {side * 9.39f, 1.22f + i * 1.232f, 1}, .523f, i % 2 ? gold : white);
        m.rod({side * 9.39f, 12.241f, 0}, {side * 9.39f, 15.78f, 0}, 2.211f, .059f, 0x1ce8e7, 6, Luz);
        star3(m, {side * 9.39f, 15.598f, .145f}, .84f, gold);
    }
    arch(m, {0, 0, 0}, 15.04f, 14.392f, 1.36f, 0xde326c, 22);
    for (int j = 0; j < 33; j++) {
        float a = PI * j / 32;
        m.ball({cosf(a) * 8.207f, 6.886f + sinf(a) * 8.207f, .824f}, {.313f, .313f, .181f},
               j % 2 ? gold : white, 6, 4, Luz);
    }
    m.box({0, 8.739f, .257f}, {15.62f, 2.526f, .541f}, 0x672479);
    m.label({0, 8.739f, .601f}, "FERIA DE ALMERÍA", 1.33f, 14.551f, gold);
}
} // namespace
void wheel3d(Mesh& m, float time) {
    Pose old = m.pose;
    for (float s : {-1.f, 1.f})
        for (float a : {-1.f, 1.f})
            m.rod({s * 10, -24, a * 3.707f}, {0, 0, a * 2.612f}, .479f, .343f, 0xff9832, 7, Luz);
    m.pose = old.roll(time * .123f);
    Pose turn = m.pose;
    torus(m, {}, 19.57f, .367f, 0xffce32, 32);
    torus(m, {}, 17.6f, .175f, 0xf75cb3, 32);
    for (int j = 0; j < 16; j++) {
        auto p = fwd(j * TAU / 16);
        V3 v = V3{p.x, -p.z, 0} * 19.56f;
        m.rod({}, v, .107f, .152f, j % 2 ? 0x73ffff : 0xffe6c6, 5, Luz);
        m.pose = turn.moved(v).roll(-time * .123f);
        // Las cabinas se miran desde abajo: llevan fondo.
        m.roundBox({0, -1.7f, 0}, {2.884f, 1.291f, 3.319f}, .519f, itemColors[1 + j % 6], Luz, 1, true);
        m.box({0, -1.031f, 0}, {2.477f, 1.257f, 2.484f}, 0x59487b, Cristal);
        m.box({0, -.415f, 0}, {3.212f, .329f, 3.034f}, 0xffefb5, Luz);
        m.pose = turn;
    }
    star3(m, {0, 0, 1.867f}, 4.539f, 0xffbd36, Luz, 8);
    m.pose = old;
}
void Town::docks() {
    if (id == 0) {
        beach(land.piece({0, 130}, 164));
        auditorium(atSite({116, 1, 71}, 26, 15));
        auto& m = atSite({-124, 1, 77}, 15, -27);
        fountain(m, {}, 5.267f);
        for (float x : {-1.f, 1.f}) {
            m.pose = m.pose.moved({x * 8.46f, 0, 0});
            palm(m, 8);
            m.pose = m.pose.moved({-x * 8.46f, 0, 0});
        }
        auto& sign = atSite({21, 1, 103}, 8, 70);
        sign.roundBox({0, .85f, 0}, {7.4f, 1.6f, .25f}, .1f, 0x0472b2);
        sign.label({0, .85f, .15f}, "EL ZAPILLO", .92f, 6.7f, white);
    } else if (id == 1) {
        wharf(atSite({38, 0, 26}, 17));
        land.scenes.back().center = {38, 112};
        land.scenes.back().extent = 115;
        for (int j = 1; j < 7; j++) {
            auto& pillar = atSite({38, 1, 26.f - j * 12}, 7);
            pillar.pose = pillar.pose.yaw(PI * .5f);
            arch(pillar, {}, 10.922f, 11.774f, 8.533f, 0xd4ad82);
            pillar.box({0, 12.541f, 0}, {12, 1.313f, 9.332f}, 0x93492e);
        }
        station(atSite({69, 4, -91}, 29, -148));
        auto& m = atSite({-69, 2, 47}, 11, 0);
        fountain(m, {}, 5.81f);
        for (float side : {-1.f, 1.f})
            cypress(m, {side * 9.41f, 0, 0}, 8.9f);
    } else if (id == 2) {
        lighthouse(atSite({193, 1, 104}, 9), false);
        auto& pier = land.piece({185, 100}, 32);
        pier.box({186, -.014f, 104}, {32, 1.893f, 19}, 0xa49d88);
        auto& fort = atSite({-192, 18, -70}, 15, 0);
        fort.rod({0, -21, 0}, {0, 0, 0}, 32, 13, 0xc18965, 9, Roca);
        lighthouse(fort, true);
        for (int j = 0; j < 7; j++) {
            auto& b = atSite({j * 16.f + 9, -.471f, 64}, 6, j * 4);
            b.pose = b.pose.scaled(j % 2 ? 1.32f : 1.75f);
            boat(b, j % 2 ? 0x177db7 : 0xff6a44, j % 3);
        }
        for (int j = 0; j < 4; j++) {
            auto& m = atSite({-107 + j * 25.f, 2, -23}, 12, 12);
            m.rod({0, -3, 0}, {0, 16.827f, 0}, 1.42f, 1.124f, 0xf58224, 7);
            m.box({0, 15, 0}, {4.327f, 3.313f, 4.251f}, 0xe45823);
            m.box({0, 15, 2.17f}, {3.41f, 1.534f, .189f}, 0x1289a2, Cristal);
            m.rod({0, 16, 0}, {6, 26, 13}, .743f, .458f, 0xff9817, 5);
            m.rod({0, 21, 0}, {6, 26, 13}, .112f, .099f, iron, 5);
            m.rod({6, 26, 13}, {6, 10, 13}, .081f, .077f, iron, 5);
            m.box({6, 9, 13}, {3.48f, 2.569f, 4.732f}, j % 2 ? 0x2175ac : 0xd74420);
        }
    } else {
        auto& gate = atSite(t.get(57).p, 11, 90);
        fairGate(gate);
        lots.push_back({{94, 43}, 25});
        stadium(atSite({96, 3, -37}, 51, 0));
        for (int i = 0; i < 16; i++) {
            auto a = t.get(105.f + i * 62.f);
            auto& string = land.piece(a.p.flat(), 18);
            string.pose = Pose{a.p}.yaw(a.yaw);
            float span = t.shortcut.bump(105.f + i * 62.f) > .001f ? 14.91f : 8.28f;
            for (float edge : {-1.f, 1.f})
                string.cylinder({span * edge, 3.93f, 0}, .081f, 8.088f, iron, 6);
            for (int j = -9; j <= 9; j++) {
                float h = 6.01f + .023f * j * j;
                string.ball({j * span / 9.f, h, 0}, {.21f, .31f, .217f}, itemColors[1 + (j + 12) % 6], 7, 4,
                            Luz);
                if (j < 9)
                    string.rod({j * span / 9.f, h + .33f, 0},
                               {(j + 1) * span / 9.f, 6.34f + .023f * (j + 1) * (j + 1), 0}, .037f, .037f,
                               iron, 4);
            }
        }
        for (int j = 0; j < 38; j++) {
            float s = t.length * (j + .41f) / 38;
            auto p = t.get(s);
            float d = (j % 3 ? -1 : 1) * 18.8f;
            if (!open(p.pos(d).flat(), 7.4f))
                continue;
            auto& m = byRoad(s / t.length, d, 7.86f);
            Color c = j % 2 ? 0xe82549 : 0x048669;
            m.box({0, .087f, 0}, {14, 6, 10}, cream);
            m.box({0, 3.116f, 0}, {14.42f, .491f, 10.29f}, c, Luz);
            m.face({0, 1.492f, 5.02f}, 12, 2.983f, 0xe89c41, Luz);
            for (int k = -3; k <= 3; k++)
                m.box({2.f * k, 1.369f, 5.21f}, {.349f, 3.45f, .417f}, k % 2 ? c : white, Luz);
            m.tri({-7, 3.28f, 5}, {7, 3.28f, 5}, {0, 5.917f, 5}, c);
            for (float side : {-1.f, 1.f})
                m.quad({side * 7.54f, 3.241f, 5.06f}, {0, 5.983f, 5.06f}, {0, 5.983f, -5.02f},
                       {side * 7.54f, 3.241f, -5.02f}, c);
            m.label({0, 3.931f, 5.09f}, "FERIA", .719f, 6.8f, white);
        }
    }
    if (id < 3) {
        auto& m = land.piece({0, 230}, 235);
        for (int j = 0; j < 13; j++) {
            m.pose = Pose{{(j - 6) * 31.f, -.477f, 217.f + 47 * sinf(j * 3.753f)}}.yaw(j * 4).scaled(1.6f);
            if (id == 1 && fabsf(m.pose.p.x - 38) < 15)
                continue;
            boat(m, j % 2 ? 0x0d73ab : 0xff8045, true);
        }
    }
}
} // namespace kart::city3d
namespace kart {
void attractions(Mesh& m, const Track& t, float time, V3 eye) {
    if (t.id == 3) {
        m.pose = Pose{{94, 26, 43}}.yaw(.611f);
        city3d::wheel3d(m, time);
        m.pose = {};
    }
    if (t.id <= 2 || t.id == 6) {
        for (int j = 0; j < 9; j++) {
            float a = time * .336f + 1.24f * j;
            m.pose = Pose{{59 * sinf(a), 11 + 2 * sinf(a * 2.381f) + 1.15f * j, 137 + cosf(a) * 41}}.yaw(
                a + PI * .5f);
            // Pegada a la cámara solo se verían dos triángulos sueltos.
            const V3 off = m.pose({}) - eye;
            if (dot(off, off) < sq(14))
                continue;
            float wing = .473f * sinf(6 * time + j);
            for (float s : {-1.f, 1.f}) {
                m.tri({0, 0, -.244f}, {s * .657f, .226f, 0}, {0, 0, .237f}, white, Luz);
                m.tri({s * .494f, .209f, -.076f}, {s * 1.172f, wing, .13f}, {s * .56f, .201f, .223f},
                      city3d::cream, Luz);
            }
        }
        m.pose = {};
    }
}
} // namespace kart
