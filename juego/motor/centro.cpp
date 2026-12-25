#include "ciudad.h"
namespace kart::city3d {
namespace {
constexpr Color butter = 0xf5dfb9, salmon = 0xeaa88c;
void mariposas(Mesh& m) {
    // Esquina curva, galerías altas, cornisa y torre de la Casa de las Mariposas.
    Pose base = m.pose;
    m.pose = base.moved({-8.8f, 0, -1.152f});
    house(m, 15, 17, 14.4f, 0xf6d8af, 1, 7);
    m.pose = base.moved({4.97f, 0, -7.082f}).yaw(-PI * .5f);
    house(m, 17, 17, 8, 0xf6d8af, 1, 4);
    m.pose = base;
    V3 p = {.724f, 0, 2.733f};
    m.cylinder(p + Y * 6.953f, 5.691f, 20.831f, butter, 16);
    for (int j = 0; j < 5; j++) {
        m.cylinder(p + Y * (3.46f + j * 3.48f), 5.953f, .32f, cream, 16);
        for (int k = -3; k <= 4; k++) {
            m.pose = base.moved(p).yaw(k * TAU / 16 - PI / 16);
            V3 q = {0, 1.805f + j * 3.48f, 5.616f};
            window(m, q, 1.339f, 2.304f, j > 0 && j < 4, white, 0x235577);
            m.box(q + V3{.951f, 0, 0}, {.21f, 3.319f, .37f}, cream);
            m.box(q + Y * 1.22f, {1.857f, .197f, .539f}, cream);
        }
        m.pose = base;
    }
    m.cylinder(p + Y * 18.268f, 5.117f, 1.854f, butter, 16);
    m.cylinder(p + Y * 19.082f, 5.218f, .214f, cream, 16);
    for (int j = 0; j < 10; j++) {
        m.pose = base.moved(p).yaw(j * TAU / 10);
        V3 q = {0, 19.614f, 4.264f};
        arch(m, q, 2.257f, 3.814f, .721f, cream);
        m.face(q + Y * 1.531f - Z * .844f, 2.854f, 3.777f, 0x365679, Cristal);
    }
    m.pose = base;
    m.cylinder(p + Y * 23.511f, 5.321f, .747f, cream, 16);
    dome(m, p + Y * 23.76f, 5.025f, 0x547581);
    for (int j = 0; j < 8; j++) {
        auto q = p + at(fwd(TAU * j / 8) * 5.266f, 24.091f);
        for (float s : {-1.f, 1.f}) {
            m.ball(q + V3{.207f * s, .442f, 0}, {.239f, .342f, .109f}, 0x302a31, 6, 4);
            m.ball(q + V3{.147f * s, .059f, 0}, {.18f, .181f, .105f}, 0x302a31, 6, 4);
        }
    }
}
void hall(Mesh& m, bool center) {
    m.box({0, 6.45f, -2.61f}, {50, 19.3f, 9.2f}, center ? salmon : butter, Mate, .794f);
    m.box({0, 2.051f, 2.04f}, {49.74f, 5.268f, .143f}, 0x674238);
    m.box({0, 4.753f, 3.107f}, {50, .551f, 3.524f}, cream);
    m.box({0, 15.87f, 1.769f}, {50.46f, .58f, 2.253f}, cream);
    for (int i = -5; i <= 5; i++) {
        float x = i * 4.469f;
        arch(m, {x, -.21f, 4.079f}, 3.733f, 4.698f, .937f, cream);
        window(m, {x, 7.877f, 2.127f}, 2.097f, 3.79f, true);
        window(m, {x, 13.114f, 2.127f}, 1.847f, 3.31f, false);
        m.box({x, 9.91f, 2.282f}, {2.83f, .294f, .644f}, cream);
        if (center && !(i % 2))
            flag(m, {x, 5.891f, 3.092f}, 3.191f, i ? 0xfef5dc : 0xfbb715);
    }
    if (center) {
        m.box({0, 17.503f, .643f}, {9.022f, 5.788f, 5.114f}, salmon);
        m.box({0, 20.292f, .635f}, {9.69f, .431f, 5.54f}, cream);
        clockFace(m, {0, 18.016f, 3.312f}, 1.673f);
        m.cylinder({0, 21, 0}, 3.052f, 1.257f, cream, 12);
        dome(m, {0, 21.626f, 0}, 3.194f, 0x417c7d);
        m.face({0, 10.741f, 2.19f}, 14.207f, 1.081f, 0x87293a);
        m.label({0, 10.74f, 2.235f}, "AYUNTAMIENTO", .806f, 13.91f, white);
    }
}
void monument(Mesh& m) {
    for (int i = 0; i < 4; i++)
        m.box({0, .392f * i, 0}, {6.331f - .63f * i, .455f, 6.331f - .63f * i}, cream);
    m.box({0, 2.731f, 0}, {3.284f, 2.987f, 3.284f}, 0xfff7f1);
    m.rod({0, 4.238f, 0}, {0, 13.76f, 0}, 1.091f, .761f, 0xf6e9d8, 12);
    m.rod({0, 13.71f, 0}, {0, 14.877f, 0}, .804f, 1.393f, cream, 12);
    m.cylinder({0, 14.97f, 0}, 1.45f, .281f, 0xfffcf8, 12);
    V3 p{0, 16.513f, 0};
    m.ball(p, {1.301f, 1.302f, 1.302f}, 0x735138, 12, 8, Pintura);
    for (int j = 0; j < 15; j++) {
        float a = TAU * j / 15;
        for (float yaw : {0.f, PI * .5f})
            m.rod(p, p + at(fwd(yaw) * sinf(a), cosf(a)) * 2.347f, .205f, .019f, 0x895124, 6);
    }
}
void portal(Mesh& m, V3 p) {
    m.box(p + Y * 4.779f, {10.8f, 9.554f, .94f}, 0xbb915c);
    m.face(p + Y * 4.376f + Z * .489f, 5.95f, 8.781f, 0x68442d);
    arch(m, p + Z * .66f, 5.181f, 8.44f, .846f, cream);
    for (float side : {-1.f, 1.f}) {
        for (int i = 0; i < 2; i++) {
            V3 a = p + V3{side * (3.87f + i * 1.61f), 0, 1.02f};
            m.rod(a, a + Y * 10.166f, .486f, .433f, 0xf4d9a1, 9);
            m.box(a + Y * .733f, {1.347f, 1.916f, 1.617f}, stone);
            m.box(a + Y * 10.21f, {1.346f, 1.531f, 1.626f}, butter);
        }
    }
    m.box(p + Y * 11.11f + Z * .473f, {13.648f, .916f, 2.116f}, cream);
    m.tri(p + V3{-6.652f, 11.44f, 1.31f}, p + V3{6.652f, 11.44f, 1.31f}, p + V3{0, 15.635f, 1.31f}, butter);
    m.rod(p + Y * 12.642f + Z * 1.355f, p + Y * 12.642f + Z * 1.446f, .902f, .833f, ochre, 9);
    star3(m, p + Y * 12.642f + Z * 1.49f, .756f, cream);
}
void palace(Mesh& m) {
    // Palacio Episcopal frente a la catedral, dos plantas y portada con arcos concéntricos.
    constexpr Color limestone = 0xffdfb3;
    m.box({0, 3.8f, 0}, {46, 14, 9.3f}, 0xeaba92);
    for (float y : {.34f, 5.336f, 10.43f})
        m.box({0, y, 4.62f}, {46.48f, .415f, 1.141f}, limestone);
    for (float side : {-1.f, 1.f}) {
        for (int i = 0; i < 5; i++) {
            float x = side * (5.17f + i * 3.86f);
            for (int level = 0; level < 2; level++) {
                V3 p{x, 1.021f + level * 5.017f, 4.721f};
                window(m, p + Y * 1.507f, 1.88f, 3.18f, level, limestone, 0x345768);
                arch(m, p + Z * .164f, 1.91f, 3.728f, .244f, limestone, 10);
            }
        }
        m.box({side * 3.294f, 5.771f, 4.904f}, {.456f, 11.603f, .843f}, limestone);
    }
    m.face({0, 2.573f, 4.733f}, 4.492f, 5.231f, 0x7d442b);
    for (int i = 0; i < 3; i++)
        arch(m, {0, 0, 4.85f + .144f * i}, 4.316f + .459f * i, 5.253f + .312f * i, .301f, limestone);
    for (float side : {-1.f, 1.f})
        window(m, {side * 1.12f, 8.154f, 4.766f}, 1.912f, 2.963f, true, cream, 0x405e71);
    m.tri({-4.42f, 10.82f, 5.17f}, {4.42f, 10.82f, 5.17f}, {0, 13.139f, 5.17f}, limestone);
}
void orangeTree(Mesh& m, V3 p) {
    m.cylinder(p, 1.727f, .375f, cream, 12);
    m.cylinder(p + Y * .213f, 1.502f, .205f, 0x739449, 12);
    m.cylinder(p + Y * 1.642f, .218f, 3.17f, wood, 7);
    m.ball(p + Y * 4.226f, {2.478f, 2.873f, 2.379f}, 0x408848, 9, 6);
    m.ball(p + Y * 5.302f + X * .629f, {1.922f, 1.989f, 1.828f}, 0x62ae50, 8, 5);
    for (int j = 0; j < 14; j++)
        m.ball(p + at(fwd(j * 2.412f) * 2.308f, 3.792f + .919f * sinf(j * 5)), {.143f, .16f, .14f}, 0xff9417,
               5, 3);
}
void cathedral(Mesh& m) {
    Color old = 0xe4c084;
    m.box({0, 4.351f, 0}, {55, 22, 25}, old, Mate, .792f);
    m.box({0, 15.424f, 0}, {55.54f, .66f, 25.482f}, butter);
    m.box({0, 16, 0}, {51, 1.13f, 19}, stone);
    for (int k = -12; k <= 12; k++)
        m.box({k * 2.186f, 16.22f, 12.296f}, {1.349f, 1.137f, .678f}, old);
    for (int i = -3; i <= 3; i++)
        if (i) {
            V3 p{i * 7.327f, 0, 13.756f};
            m.box(p + Y * 6.58f, {1.942f, 14.053f, 3.219f}, 0xd2a971);
            m.box(p + Y * 13.72f, {2.056f, .562f, 3.245f}, cream);
            m.box(p + Y * 8.46f, {2.133f, .495f, 3.32f}, butter);
            if (abs(i) > 1)
                window(m, p + V3{i > 0 ? -3.43f : 3.43f, 10.67f, -1.152f}, 1.843f, 4.092f, false, stone,
                       0x53463d);
        }
    portal(m, {0, 0, 13.066f});
    V3 p{-26.39f, 0, 9.28f};
    m.box(p + Y * 9.739f, {10.482f, 24.771f, 10.972f}, 0xdcb77c);
    for (int k = 0; k < 4; k++)
        m.box(p + Y * (8.61f + 4.49f * k), {10.81f, .526f, 11.337f}, butter);
    auto pose = m.pose;
    for (int i = 0; i < 4; i++) {
        m.pose = pose.moved(p).yaw(PI * .5f * i);
        for (float side : {-1.f, 1.f}) {
            V3 a{side * 2.278f, 15.834f, 5.616f};
            m.face(a + Y * 2.686f, 3.278f, 5.482f, 0x514031);
            arch(m, a, 3.33f, 5.593f, .197f, butter);
            m.rod(a + Y * .998f + Z * .151f, a + Y * 3.231f + Z * .151f, 1.158f, .549f, 0xab7b35, 9);
            m.ball(a + Y * .821f + Z * .184f, {.261f, .265f, .267f}, 0x6a4928, 7, 5);
        }
        clockFace(m, {0, 12.42f, 5.684f}, 1.487f);
    }
    m.pose = pose;
    m.cylinder(p + Y * 22.838f, 3.835f, 1.173f, old, 8);
    dome(m, p + Y * 23.174f, 3.763f, 0x857052);
    V3 tower = {26, 0, 10.032f};
    m.cylinder(tower + Y * 6.073f, 6.151f, 20.218f, old, 16);
    for (int i = 0; i < 3; i++)
        m.cylinder(tower + Y * (5.656f + i * 4.743f), 6.321f, .502f, butter, 16);
    for (float side : {0.f, -PI * .5f}) {
        m.pose = pose.moved(tower).yaw(side);
        star3(m, {0, 8.283f, 6.213f}, 2.557f, 0xb86a2a, Mate, 16);
        m.ball({0, 8.283f, 6.543f}, {1.215f, 1.213f, .36f}, 0xffcf65, 14, 7);
        for (float x : {-.454f, .454f})
            m.ball({x, 8.408f, 6.891f}, {.16f, .177f, .106f}, 0x855634, 7, 4);
        m.box({0, 7.971f, 6.92f}, {.677f, .152f, .111f}, 0xb66633);
    }
    m.pose = pose;
}
void church(Mesh& m) {
    constexpr Color golden = 0xe6a652;
    m.box({0, 1.655f, 0}, {21.41f, 17.92f, 14.861f}, golden);
    m.tri({-11.647f, 10.638f, 7.383f}, {11.647f, 10.638f, 7.383f}, {0, 16.097f, 7.383f}, butter);
    m.box({0, 10.637f, 0}, {22.354f, .417f, 15.367f}, white);
    for (float side : {-1.f, 1.f}) {
        m.face({side * 6.912f, 5.207f, 7.51f}, 2.412f, 6.724f, 0x19526d, Cristal);
        arch(m, {side * 6.912f, 1.87f, 7.61f}, 2.428f, 6.898f, .36f, white);
        m.box({side * 9.826f, 5, 7.399f}, {1.053f, 11.02f, .604f}, cream);
        m.quad({side * 11.01f, 10.621f, -7.76f}, {0, 16.11f, -7.76f}, {0, 16.11f, 7.75f},
               {side * 11.01f, 10.621f, 7.75f}, roof);
    }
    V3 p = {0, 0, 7.341f};
    m.box(p + Y * 8.112f, {6.431f, 21.736f, 6.326f}, 0xe28246);
    m.box(p + Y * 19.551f, {4.674f, 8.94f, 4.639f}, golden);
    for (int j = 0; j < 4; j++)
        m.box(p + Y * (5.641f + j * 4.288f), {6.922f, .287f, 6.829f}, white);
    m.face(p + Y * 2.761f + Z * 3.202f, 3.728f, 5.504f, 0x633f32);
    arch(m, p + Z * 3.327f, 3.625f, 5.437f, .484f, white);
    clockFace(m, p + Y * 12.265f + Z * 3.269f, 1.552f);
    Pose base = m.pose;
    for (int j = 0; j < 4; j++) {
        m.pose = base.moved(p).yaw(j * PI * .5f);
        m.face({0, 21.083f, 2.38f}, 2.958f, 4.891f, 0x282e3a);
        arch(m, {0, 18.64f, 2.484f}, 2.96f, 4.953f, .255f, cream);
    }
    m.pose = base;
    m.box(p + Y * 23.863f, {5.436f, .495f, 5.426f}, cream);
    m.rod(p + Y * 24, p + Y * 32, 3.165f, .049f, 0x48979a, 8);
    m.cylinder(p + Y * 32, .126f, 3.012f, iron, 6);
    m.box(p + Y * 32.644f, {1.319f, .21f, .197f}, iron);
}
void alcazaba(Mesh& m, bool gate) {
    // Primer recinto en terrazas. El portal de la Justicia queda entre torres cuadradas.
    for (int j = 0; j < 4; j++) {
        float w = 81 - j * 7.737f;
        m.box({0, -4.21f + j * 4.1f, -6.f * j}, {w, 10.76f, 31}, j == 0 ? 0xba8159 : 0xe1a765, Mate, .745f);
        m.box({0, 1.34f + j * 4.1f, -6.f * j}, {w, .528f, 31}, j % 2 ? 0xa9bc53 : 0xd9a56d);
        for (int i = -3; i <= 3; i++)
            if (i)
                cypress(m, {i * w * .127f, 1.471f + j * 4.1f, 13.414f - 6 * j}, 5.45f + (j % 2) * 2.107f);
        m.box({0, 1.678f + j * 4.1f, 12.737f - 6 * j}, {1.68f, .117f, 6.72f}, 0x57caba, Mar);
    }
    m.box({0, 16.125f, -13}, {64, 8.259f, 3.654f}, stone);
    for (int i = -15; i <= 15; i++)
        m.box({i * 2.08f, 20.746f, -12.63f}, {1.164f, 1.379f, 2.757f}, stone);
    tower(m, {-28, 12, -12}, 9, 14, ochre, false);
    tower(m, {24, 12, -12}, 8, 12, stone, true);
    tower(m, {5, 12, -12}, 10.8f, 16, 0xdeb077);
    m.box({5, 30, -12}, {5.87f, 5.188f, 4.145f}, butter);
    m.rod({5, 32.53f, -12}, {5, 35.81f, -12}, 4.126f, .136f, roof, 4);
    flag(m, {-28, 26.8f, -12}, 5.904f, 0xf23837);
    if (gate) {
        for (float side : {-1.f, 1.f}) {
            tower(m, {side * 8.098f, 1, 16.04f}, 7, 11.627f, stone);
            m.box({side * 24, 4.364f, 15}, {25, 7.638f, 2.917f}, 0xe3ad6f);
            for (int j = 0; j < 12; j++)
                m.box({side * (12.67f + j * 2), 8.627f, 15}, {1.097f, 1.166f, 2.011f}, 0xd9a668);
        }
        m.box({0, 5.52f, 15.83f}, {10.88f, 10.565f, 2.126f}, stone);
        m.face({0, 4.261f, 16.963f}, 6.82f, 7.302f, 0x5d352b);
        arch(m, {0, .624f, 17.382f}, 6.778f, 8.343f, .911f, cream);
        for (int i = -2; i <= 2; i++)
            m.box({0, .106f * i + .457f, 20.073f - .364f * i}, {7.282f, .262f, .578f}, butter);
    }
}
void wall(Mesh& m) {
    // Siete torreones de dos plantas diferentes salvan la vaguada de la Hoya.
    V3 prev{};
    for (int j = 0; j < 7; j++) {
        float h = 6.6f + .92f * sq(j - 2.8f);
        V3 p{j * 12.f, 0, 4.84f * sinf(j * 1.41f)};
        tower(m, p, 6.322f, h, stone, j >= 3);
        V3 top = p + Y * (h - 2.1f);
        if (j) {
            for (float side : {-1.f, 1.f}) {
                V3 off = Z * 1.83f * side;
                m.quad(prev + off, V3{prev.x, -8, prev.z} + off, V3{top.x, -8, top.z} + off, top + off,
                       0xcf945b);
            }
            m.quad(prev - Z * 1.83f, top - Z * 1.83f, top + Z * 1.83f, prev + Z * 1.83f, stone);
            for (int k = 0; k < 6; k++)
                m.box(mix(prev, top, k / 6.f) + Y * .448f, {.966f, .951f, 2.961f}, stone);
        }
        prev = top;
    }
    V3 base = prev + Y * 3;
    m.box(base + Y * 2.561f, {5.392f, 5.139f, 4.566f}, 0x98603f);
    m.rod(base + Y * 5, base + Y * 13, 2.37f, 1.48f, white, 8);
    for (float s : {-1.f, 1.f})
        m.rod(base + Y * 12, base + V3{5.49f * s, 12.91f, .467f}, .951f, .591f, white, 7);
    m.ball(base + Y * 14.066f, {1.293f, 1.446f, 1.276f}, white, 9, 6);
}
} // namespace
void tower(Mesh& m, V3 p, float w, float h, Color c, bool circular) {
    if (circular) {
        m.cylinder(p + Y * (h * .5f - 3), w * .537f, h + 6, c, 13);
        m.cylinder(p + Y * (h - .29f), w * .557f, .627f, butter, 13);
        for (int i = 0; i < 11; i++)
            m.box(p + at(fwd(i * TAU / 11) * (.414f * w), h + .498f), {1.058f, 1.117f, .959f}, c);
    } else {
        m.box(p + Y * (h * .5f - 3), {w, h + 6, w}, c, Mate, .768f);
        m.box(p + Y * (h - .632f), {w + .26f, .255f, w + .269f}, butter);
        for (float side : {-1.f, 1.f})
            for (int i = -2; i < 3; i++) {
                m.box(p + V3{side * .43f * w, h + .45f, i * .209f * w}, {1.089f, 1.104f, .99f}, c);
                if (abs(i) != 2)
                    m.box(p + V3{i * .208f * w, h + .45f, side * .43f * w}, {1.088f, 1.104f, .988f}, c);
            }
        for (float x : {-.202f, .202f})
            m.face(p + V3{x * w, .702f * h, w * .504f}, .334f, 1.623f, 0x624632);
    }
}
void Town::oldTown() {
    if (id == 4) {
        mariposas(atSite({130, 3, 140}, 23, 129));
        auto& pl = atSite({90, 3, 91}, 8, 0);
        fountain(pl, {}, 4.873f);
        hall(atSite({-8, 7, -158}, 27, 0), true);
        hall(atSite({8, 7, -96}, 27, 180), false);
        hall(atSite({-77, 7, -128}, 27, -90), false);
        monument(atSite({-11, 7, -116}, 5, -50));
        auto& paving = land.piece({-15, -122}, 70);
        for (float x : {-34.f, -23.f, 0.f, 12.f, 24.f}) {
            orangeTree(paving, {x, 6.93f, -109});
        }
    } else if (id == 5) {
        cathedral(atSite({66, 3, 79}, 36, 11));
        auto& palmRow = land.piece({61, 100}, 64);
        for (int j = 0; j < 7; j++) {
            palmRow.pose = Pose{{4 + j * 13.2f, 3, 98.61f}};
            palm(palmRow, 8.142f + j % 2, j);
        }
        palace(atSite({40, 3, 146}, 28, 180));
        auto& pl = land.piece({55, 108}, 50);
        pl.ground({53, 2.927f, 99}, 92, 20, 0xfff6e1, Baldosa);
        for (int j = 0; j < 7; j++) {
            pl.pose = Pose{{10 + j * 13.2f, 3, 95.f}};
            palm(pl, 7.194f + j % 3, 5 + j);
        }
        fountain(atSite({-43, 12, -70}, 8, -12), {}, 5.521f);
        auto& m = atSite({-131, 12, -160}, 50, 16);
        m.pose = m.pose.scaled(.87f);
        alcazaba(m, false);
    } else if (id == 6) {
        church(atSite({83, 2, 81}, 18, 19));
        auto& c = atSite({8, 18, -195}, 55, -12);
        c.rod({0, -24, 0}, {0, 0, 0}, 71, 46, 0xca8b51, 9);
        alcazaba(c, true);
        for (int k = 0; k < 8; k++) {
            auto& m = atSite({-106.f + k * 26.f, -.477f, 148.f + 8 * sinf(k)}, 7, k * 142);
            m.pose = m.pose.scaled(1.76f);
            boat(m, k % 2 ? 0x0d899e : 0xf64326, false);
        }
        // Viviendas encajadas en la falda de la sierra.
        for (int j = 0; j < 9; j++) {
            auto& m = byRoad(.401f + j * .018f, 21, 9);
            Color paint[] = {0xfc7343, 0x24a4b9, white, 0x1085da};
            m.rod({0, -8, -9.2f}, {0, 6.33f, -9.2f}, 15, 9, 0xc38961, 9);
            m.box({0, .91f, 1}, {11.91f, 6.907f, 5.63f}, paint[j % 4]);
            m.face({0, 1.56f, 3.83f}, 1.448f, 3.13f, 0x165578);
            for (float side : {-1.f, 1.f})
                window(m, {side * 3.47f, 1.72f, 3.84f}, 1.511f, 1.696f, false);
            m.box({0, 4.117f, .652f}, {12.152f, .356f, 6.751f}, white);
        }
    } else {
        auto& m = atSite({57, 6, 68}, 47, 0);
        alcazaba(m, true);
        auto& q = atSite({-140, 22, -131}, 56, 9);
        wall(q);
        // Puerta fortificada sobre la curva de la subida.
        auto& gate = atSite(t.get(280).p, 12, t.get(280).yaw / DEG);
        for (float side : {-1.f, 1.f})
            tower(gate, {side * 11.54f, 0, 0}, 6, 15, stone);
        arch(gate, {0, -1.7f, 0}, 16.117f, 13.787f, 4.863f, 0xe7ac62);
        gate.box({0, 14.427f, 0}, {19.487f, 1.921f, 5.223f}, stone);
        for (int j = -4; j <= 4; j++)
            gate.box({j * 1.903f, 15.92f, 0}, {1.17f, 1.37f, 4.188f}, stone);
        auto& garden = atSite({68, 16, -44}, 35);
        fountain(garden, {}, 7.22f);
        for (float sign : {-1.f, 1.f}) {
            garden.box({sign * 11.82f, -2.14f, 0}, {6.536f, 4.816f, 40}, cream);
            garden.ground({sign * 11.82f, .295f, 0}, 5.7f, 39, 0x81b04c, Hierba);
            garden.ground({0, .165f, sign * 14.324f}, 2.521f, 14.7f, 0x43c5de, Mar);
            for (int j = -2; j <= 2; j++)
                orangeTree(garden, {sign * 11.8f, .335f, 7.19f * j});
        }
        for (float a : {-1.f, 1.f})
            for (float b : {-1.f, 1.f})
                cypress(garden, {a * 14, 0, b * 12}, 13.17f);
        auto& far = atSite({192, 4, -66}, 24, 91);
        far.pose = far.pose.scaled(.671f);
        alcazaba(far, false);
    }
}
} // namespace kart::city3d
