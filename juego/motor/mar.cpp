#include "ciudad.h"
namespace kart::city3d {
void auditorium(Mesh& m) {
    // Ladrillo visto, galerías longitudinales simétricas y caja escénica.
    constexpr Color brick = 0xc76645;
    m.box({0, 4.27f, 0}, {42, 15.46f, 23}, brick, Mate, .71f);
    m.box({0, 10.49f, -3.66f}, {30, 9, 16}, 0xb14f38);
    m.box({0, 14.934f, -3.66f}, {30.36f, .25f, 16.3f}, cream);
    m.box({0, 4.5f, -12}, {25, 28, 12}, brick);
    m.box({0, 18.42f, -12}, {25.41f, .384f, 12.37f}, 0x9d4833);
    m.face({0, 3.389f, 11.541f}, 33, 6.821f, 0x235975, Cristal);
    for (int i = -5; i <= 5; i++)
        m.box({i * 3.1f, 3.48f, 12}, {.76f, 7.14f, 1.81f}, 0xb85337);
    m.box({0, 6.91f, 12.38f}, {39, .722f, 3.39f}, cream);
    m.face({0, 9.3f, 11.61f}, 30, 2.246f, 0xac4934);
    m.label({0, 9.34f, 11.664f}, "AUDITORIO  MAESTRO  PADILLA", 1.096f, 27, cream);
    for (float side : {-1.f, 1.f}) {
        m.box({side * 18.6f, 6.122f, 11.74f}, {4.626f, 12.51f, 3.5f}, brick);
        m.box({side * 18.6f, 8.666f, 13.54f}, {1.542f, 6.139f, .096f}, 0x244872, Cristal);
        flag(m, {side * 14.2f, 7.3f, 13.3f}, 7, side > 0 ? 0x14903d : 0xf53839);
    }
    for (int j = 0; j < 4; j++)
        m.box({0, .177f * j, 17 - j * .613f}, {36, .31f, 1.155f}, 0xe4c6a9);
}
void beach(Mesh& m) {
    m.ground({0, 1.018f, 126.993f}, 289, 3.028f, 0x299e91);
    for (float s : {-1.f, 1.f})
        m.ground({0, 1.042f, 126.993f + s * 1.221f}, 289, .12f, white, Luz);
    for (int i = -16; i <= 16; i++) {
        float x = i * 8.637f;
        m.ground({x, 1.036f, 127}, 4, .1f, white, Luz);
        float z = i % 3 ? 136 : 141;
        V3 p = {x, .333f, z};
        Color c[] = {0xfa4053, 0x068ddb, 0xff9833, 0x05a29f};
        if (i == 6 || i == -11) {
            for (float a : {-1.f, 1.f})
                for (float b : {-1.f, 1.f})
                    m.box(p + V3{a * 1.5f, 1.6f, b * 1.24f}, {.21f, 3.9f, .21f}, white);
            m.box(p + Y * 3.422f, {4.38f, 1.38f, 3.92f}, 0xe43639);
            m.box(p + Y * 4.616f, {3.7f, 1.039f, 3.32f}, 0x2d8195, Cristal);
            m.box(p + Y * 5.25f, {4.62f, .287f, 3.96f}, white);
            m.box(p + V3{0, 3.465f, -1.98f}, {.293f, 1.1f, .041f}, white);
            m.box(p + V3{0, 3.465f, -1.98f}, {1.1f, .293f, .041f}, white);
            flag(m, p + Y * 5.27f, 2.87f, 0x11af5f);
            continue;
        }
        m.cylinder(p + Y * 1.12f, .064f, 2.83f, white, 6);
        for (int j = 0; j < 12; j++) {
            V3 a = at(fwd(TAU * j / 12)) * 1.963f, b = at(fwd(TAU * (j + 1) / 12)) * 1.963f;
            m.tri(p + Y * 2.824f, p + a + Y * 1.87f, p + b + Y * 1.87f, j % 2 ? white : c[(i + 16) % 4], Luz);
        }
        m.ground(p + X * 1.07f + Y * .018f, 1.02f, 2.984f, c[(i + 17) % 4], Luz);
    }
    for (int i = -19; i <= 19; i++) {
        m.box({i * 7.52f, .994f, 123.51f}, {.232f, 1.339f, .233f}, 0xfdf6e6);
        m.box({i * 7.52f, 1.592f, 123.51f}, {7.59f, .104f, .105f}, 0x2488bf);
    }
}
void station(Mesh& m) {
    const Color terra = 0xd27d49, frame = 0x264b58;
    for (float side : {-1.f, 1.f}) {
        float x = side * 16.141f;
        m.box({x, 3, 0}, {13.52f, 18, 14.4f}, terra, Mate, .73f);
        m.box({x, 12, 0}, {14.1f, .38f, 14.98f}, cream);
        m.box({x, 6.053f, 7.24f}, {13.7f, .363f, .43f}, cream);
        for (int j = -1; j <= 1; j++) {
            for (int k = 0; k < 2; k++) {
                V3 p = {x + j * 3.527f, 2.761f + 5.733f * k, 7.29f};
                window(m, p, 2.07f, 3.592f, false, cream, 0x255568);
                arch(m, p - Y * 1.823f + Z * .09f, 2.025f, 4.183f, .248f, cream);
            }
        }
        for (float end : {-1.f, 1.f}) {
            m.box({x + end * 6.276f, 6, 7.29f}, {.64f, 12, 1}, cream);
            m.box({x + end * 6.276f, 11.2f, 7.827f}, {.704f, .684f, .107f}, 0x318090);
        }
    }
    m.box({0, 2, 0}, {18.954f, 19, 14.2f}, frame);
    m.face({0, 6.36f, 7.35f}, 18.8f, 12.819f, 0x248cad, Cristal);
    m.tri({-9.36f, 12.69f, 7.384f}, {9.36f, 12.69f, 7.384f}, {0, 17.41f, 7.384f}, 0x3086a3, Cristal);
    for (int i = -6; i <= 6; i++) {
        float h = 17.09f - .746f * abs(i);
        m.box({1.504f * i, h * .5f, 7.433f}, {.133f, h, .143f}, frame);
    }
    for (int j = 0; j < 8; j++)
        m.box({0, 1.78f * j, 7.462f}, {18.9f, .123f, .136f}, frame);
    for (float s : {-1.f, 1.f}) {
        m.rod({0, 17.482f, 7.512f}, {9.94f * s, 12.37f, 7.512f}, .307f, .299f, frame, 5);
        m.quad({0, 17.481f, 7.422f}, {0, 17.481f, -7.42f}, {9.94f * s, 12.37f, -7.422f},
               {9.94f * s, 12.37f, 7.422f}, 0x34787e);
        m.box({9.431f * s, 6.23f, 7.445f}, {.47f, 12.59f, .494f}, frame);
        m.box({9.431f * s, 12.997f, 7.445f}, {.854f, 2.218f, .94f}, cream);
    }
    clockFace(m, {0, 14.124f, 7.629f}, 1.49f);
    m.box({0, 4.574f, 8.832f}, {19.317f, .438f, 3.365f}, frame);
    m.face({0, 6.26f, 7.65f}, 13.391f, 2.16f, cream);
    m.label({0, 6.283f, 7.69f}, "ALMERÍA", 1.563f, 11.856f, frame);
}
void wharf(Mesh& m) {
    // Cable Inglés. La vía llega desde el norte, cruza el asfalto y entra en el mar.
    constexpr Color rust = 0x9a3e26, rust2 = 0xca5e36;
    for (int j = 0; j < 15; j++) {
        float z = 12.f * j;
        float half = j < 6 ? 4.3f : 7.06f;
        V3 p{0, 0, z};
        m.box(p + V3{0, 14.17f, 5.99f}, {half * 2 + 1.23f, .526f, 12.1f}, rust);
        for (float side : {-1.f, 1.f}) {
            float x = side * half;
            m.box({x, 14.964f, z + 6}, {.109f, 1.53f, 12.05f}, rust2);
            m.box({x, 15.826f, z + 6}, {.232f, .168f, 12.07f}, 0xffbd63);
            m.box({x, 12.02f, z + 6}, {.543f, .426f, 12.06f}, rust);
            for (int k = 0; k < 4; k++) {
                float a = z + k * 3;
                m.rod({x, 12.13f, a}, {x, 14.1f, a + 1.5f}, .109f, .109f, rust2, 5);
                m.rod({x, 14.1f, a + 1.5f}, {x, 12.13f, a + 3}, .109f, .109f, rust2, 5);
            }
            if (j < 4 || j == 5)
                continue;
            m.box({x, 5.437f, z}, {.673f, 13.788f, .637f}, rust);
            m.box({x, .684f, z}, {1.746f, 3.094f, 1.692f}, 0x866756);
            if (j != 4) {
                m.box({x, 6.884f, z + 6}, {.263f, .4f, 12.04f}, rust2);
                for (float s : {-1.f, 1.f}) {
                    m.rod({x, 6.98f + s * 5.05f, z}, {x, 6.98f - s * 5.05f, z + 12}, .217f, .213f, rust2, 5);
                    m.rod({x, 2.083f, z}, {-x, 11.86f, z}, .181f, .181f, rust, 5);
                }
                m.rod({x, 12.001f, z + 6}, {x, 8.823f, z + 6}, 2.842f, 1.735f, rust, 4);
                m.rod({x, 9.237f, z + 6}, {side * (half + 4.762f), 6.017f, z + 6}, 1.333f, 1.182f, rust2, 4);
            }
        }
        if (j < 4) {
            Pose old = m.pose;
            m.pose = old.moved({0, -1, z + 6}).yaw(PI * .5f);
            arch(m, {}, 10.9f, 12.936f, 8.56f, 0xcea47b);
            m.box({0, 13.387f, 0}, {12, 1.18f, 9.324f}, 0xb67c53);
            m.pose = old;
        }
    }
}
void lighthouse(Mesh& m, bool hill) {
    float h = hill ? 12 : 19;
    if (hill) {
        m.box({0, 2.01f, 0}, {13.62f, 7.61f, 11.73f}, stone);
        m.box({0, 5.68f, 0}, {14.152f, .76f, 12.173f}, white);
        m.box({0, 8.69f, 0}, {5.11f, 5.78f, 5.11f}, white);
        for (float s : {-1.f, 1.f}) {
            m.box({s * 2.565f, 8.683f, 0}, {.083f, 5.493f, .955f}, iron);
            m.box({0, 8.683f, s * 2.565f}, {.955f, 5.493f, .083f}, iron);
        }
    } else {
        m.rod({0, -3, 0}, {0, h, 0}, 4.122f, 2.351f, 0xfef5e0, 6);
        for (int j = 0; j < 3; j++) {
            m.cylinder({0, 2.627f + j * 5.3f, 0}, 3.961f - j * .391f, .62f, 0x3184b4, 6);
            for (int k = 0; k < 6; k++) {
                auto p = at(fwd(k * PI / 3), 0);
                m.box(p * (3.627f - j * .435f) + Y * (4.8f + j * 5.29f), {.632f, 1.417f, .632f}, 0x174268);
            }
        }
    }
    m.cylinder({0, h, 0}, 3.344f, .691f, white, 12);
    m.cylinder({0, h + .865f, 0}, 2.116f, 1.146f, 0xbf3023, 10);
    m.cylinder({0, h + 2.012f, 0}, 1.852f, 1.862f, 0xfff0a7, 10, Luz);
    m.rod({0, h + 2.874f, 0}, {0, h + 4.382f, 0}, 2.34f, .038f, 0xe03037, 10);
    for (int i = 0; i < 10; i++) {
        V3 p = at(fwd(TAU * i / 10)) * 1.823f;
        m.cylinder(p + Y * (h + 2.054f), .085f, 1.989f, 0xb02c20, 6);
    }
}
} // namespace kart::city3d
