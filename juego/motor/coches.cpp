#include "modelos.h"
namespace kart {
namespace {
constexpr Color tire = 0x202436, metal = 0xa9bbc7, trim = 0x182338, light = 0xfffaca;
void wheel(Mesh& m, float side, float r, Color color, const Motion& a, bool heavy) {
    Pose old = m.pose;
    m.pose = old.pitch(-a.spin);
    const int n = a.simple ? 8 : 14;
    const float w = heavy ? .227f : .189f;
    m.rod(-X * (w * .82f), X * (w * .82f), r, r, tire, n, Goma, false);
    for (float s : {-1.f, 1.f}) {
        m.rod(X * (w * .82f * s), X * (w * s), r, r * .912f, tire, n, Goma);
        if (s != side)
            continue;
        V3 hub = X * (w * s);
        m.rod(hub, hub + X * (.023f * s), r * .68f, r * .666f, metal, n, Cromo);
        m.rod(hub + X * (.023f * s), hub + X * (.038f * s), r * .557f, r * .54f, trim, n);
        if (!a.simple) {
            for (int j = 0; j < 5; j++) {
                float angle = TAU * j / 5;
                V3 end = {0, r * .502f * cosf(angle), r * .502f * sinf(angle)};
                m.rod(hub + X * (s * .04f), hub + X * (s * .04f) + end, .046f, .027f, white, 5, Cromo);
            }
            if (heavy) {
                for (int j = 0; j < n; j++) {
                    m.pose = old.pitch(TAU * j / n - a.spin);
                    m.box({0, r - .012f, 0}, {w * 1.73f, .058f, .098f}, 0x22273b, Goma);
                }
                m.pose = old.pitch(-a.spin);
            }
        }
        m.rod(hub + X * (.037f * s), hub + X * (.065f * s), r * .29f, r * .269f, color, 8, Pintura);
    }
    m.pose = old;
}
void exhaust(Mesh& m, V3 pos, float radius, const Motion& a) {
    m.rod(pos - Z * .35f, pos, radius, radius * 1.2f, metal, 10, Cromo);
    m.rod(pos, pos + Z * .019f, radius * .92f, radius * .91f, a.boost > 0 ? 0xffffca : 0x151b29, 10, Luz);
    if (a.boost > 0) {
        float len = (.94f + .194f * sinf(46 * a.time + 23 * pos.x)) * (1 + a.speed * .49f);
        m.rod(pos, pos + Z * len, radius * 1.4f, 0, 0x24eeff, 7, Luz);
        m.rod(pos + Z * .01f, pos + Z * (len * .64f), radius * 1.64f, 0, 0xffd439, 7, Luz);
        m.rod(pos + Z * .025f, pos + Z * (len * .39f), radius * 1.8f, 0, 0xfffbdf, 7, Luz);
    }
}
} // namespace
void vehicle(Mesh& m, int id, int type, int finish, const Motion& a) {
    bool before = m.reduced;
    m.reduced = a.simple;
    m.tiny = a.simple ? a.tiny : 0;
    const bool heavy = type == 1 || type == 3;
    Color c = paint(type, finish), stripe = finish == 7 ? 0x55ffef : finish == 6 ? 0xffef99 : 0xfffdf1;
    Color dark = blend(c, 0x142232, .48f);
    if (finish == 7)
        c = blend(0xf2a0ff, 0xffb0c8, .5f + .49f * sinf(3 * a.time));
    float radius = type == 3 ? .442f : heavy ? .395f : .347f;
    float length = type == 2 ? 1.09f : type == 3 ? .881f : .949f;
    Pose base = m.pose;
    for (int axle : {-1, 1}) {
        m.rod({-.91f, radius, axle * length}, {.91f, radius, axle * length}, .065f, .065f, metal, 7);
        for (float s : {-1.f, 1.f}) {
            m.pose = base.moved({s * (heavy ? .969f : .908f), radius, axle * length})
                         .yaw(axle < 0 ? a.turn * .421f : 0);
            wheel(m, s, radius, finish == 6 ? c : drivers[id].trim, a, heavy);
        }
        m.pose = base;
    }
    m.pose = base.moved({0, radius - .34f + .012f * sinf(a.time * 21) * a.speed, 0})
                 .roll(-.078f * a.lean)
                 .pitch(.02f * a.speed - .046f * a.brake);
    Pose body = m.pose;
    m.roundBox({0, .263f, 0}, {1.51f, .201f, 2.52f}, .23f, trim, Goma);
    m.roundBox({0, .403f, 0}, {1.45f, .302f, 2.382f}, .156f, c, Pintura, .74f);
    m.roundBox({0, .627f, .137f}, {.93f, .111f, .927f}, .152f, trim);
    m.roundBox({0, .792f, .492f}, {.798f, .611f, .209f}, .057f, 0x252a40);
    m.roundBox({0, .938f, .557f}, {.864f, .264f, .138f}, .051f, dark, Pintura);
    for (float s : {-1.f, 1.f}) {
        m.roundBox({s * .596f, .588f, .095f}, {.276f, .175f, 1.076f}, .095f, c, Pintura);
        m.roundBox({s * .671f, .5f, .001f}, {.236f, .187f, 1.028f}, .047f, stripe);
        if (type != 2) {
            m.rod({s * .652f, .61f, -.5f}, {s * .891f, .828f, -.5f}, .028f, .026f, trim, 5);
            m.ball({s * .917f, .821f, -.5f}, {.152f, .095f, .074f}, dark, 7, 4, Pintura);
        }
    }
    if (type == 0) {
        m.belt({.35f, 1.285f, 1.03f, -.926f, .145f}, {.69f, .958f, .683f, -.77f, .176f}, c, Pintura, .82f);
        m.roundBox({0, .694f, -.755f}, {.426f, .015f, .635f}, .04f, stripe);
        m.roundBox({0, .342f, -1.401f}, {1.882f, .252f, .304f}, .123f, c, Pintura);
        m.roundBox({0, .311f, -1.564f}, {1.594f, .065f, .038f}, .014f, stripe);
        m.roundBox({0, .624f, .933f}, {1.412f, .388f, .81f}, .124f, c, Pintura);
        for (float s : {-1.f, 1.f}) {
            m.box({s * .136f, .823f, .972f}, {.118f, .013f, .707f}, stripe);
            m.box({s * .136f, .644f, 1.342f}, {.118f, .349f, .012f}, stripe);
        }
    } else if (type == 1) {
        m.roundBox({0, .581f, -.923f}, {1.22f, .196f, .816f}, .176f, c, Pintura);
        m.roundBox({0, .613f, .945f}, {1.291f, .18f, .76f}, .16f, dark);
        for (float s : {-1.f, 1.f}) {
            m.rod({s * .579f, .438f, -1.42f}, {s * .618f, .84f, -.342f}, .079f, .078f, stripe, 7);
            m.rod({s * .659f, .531f, -.479f}, {s * .553f, 1.278f, .603f}, .055f, .054f, trim, 8);
            m.rod({s * .553f, 1.278f, .603f}, {s * .646f, .584f, 1.25f}, .063f, .061f, stripe);
            m.rod({s * .59f, .874f, -.657f}, {s * .59f, .874f, -.749f}, .119f, .129f, trim);
            m.rod({s * .59f, .874f, -.75f}, {s * .59f, .874f, -.764f}, .098f, .098f, light, 9, Luz);
        }
        m.box({0, 1.281f, .6f}, {1.257f, .097f, .128f}, trim);
        for (int j = 0; j < 4; j++)
            m.box({0, .721f, 1.173f - .11f * j}, {1.033f, .09f, .056f}, metal, Cromo);
    } else if (type == 2) {
        m.belt({.25f, .539f, 1.232f, -1.021f, .081f}, {.691f, .833f, .573f, -.727f, .167f}, c, Pintura);
        m.roundBox({0, .259f, -1.501f}, {2.029f, .113f, .419f}, .084f, c, Pintura);
        m.roundBox({0, .359f, -1.551f}, {1.933f, .068f, .19f}, .041f, stripe);
        for (float s : {-1.f, 1.f}) {
            m.box({s * .99f, .341f, -1.511f}, {.069f, .305f, .47f}, dark);
            m.roundBox({s * .712f, .464f, .031f}, {.387f, .331f, .927f}, .116f, c, Pintura);
            m.box({s * .754f, .482f, -.44f}, {.234f, .191f, .036f}, trim);
        }
        m.belt({.422f, 1.412f, .81f, .941f, .15f}, {.951f, .452f, .541f, .823f, .128f}, c, Pintura);
    } else if (type == 3) {
        m.roundBox({0, .646f, -.942f}, {1.409f, .403f, .86f}, .092f, c, Pintura);
        m.roundBox({0, .665f, .95f}, {1.411f, .529f, .822f}, .071f, c, Pintura);
        m.box({0, .551f, -1.389f}, {.769f, .289f, .06f}, trim);
        for (int j = -3; j <= 3; j++)
            m.box({j * .096f, .553f, -1.428f}, {.045f, .24f, .025f}, metal, Cromo);
        for (float s : {-1.f, 1.f}) {
            m.roundBox({s * .868f, .783f, -.947f}, {.549f, .092f, .75f}, .075f, trim);
            m.roundBox({s * .868f, .783f, .904f}, {.549f, .092f, .78f}, .075f, trim);
            m.rod({s * .561f, .559f, .575f}, {s * .541f, 1.172f, .575f}, .061f, .063f, trim);
        }
        m.rod({0, .79f, 1.264f}, {0, .79f, 1.47f}, .341f, .34f, tire, 13, Goma);
        m.rod({0, .79f, 1.471f}, {0, .79f, 1.492f}, .203f, .188f, metal, 10, Cromo);
    } else if (type == 4) {
        m.ball({0, .533f, -.816f}, {.721f, .303f, .671f}, c, 14, 7, Pintura);
        m.ball({0, .523f, .859f}, {.746f, .336f, .62f}, c, 14, 7, Pintura);
        m.ball({0, .515f, -1.427f}, {.42f, .143f, .111f}, trim, 12, 6);
        for (float s : {-1.f, 1.f})
            for (float z : {-1.f, 1.f}) {
                m.ball({s * .876f, .549f, z * .933f}, {.294f, .253f, .506f}, c, 10, 6, Pintura);
                m.rod({s * .47f, .543f, z * 1.225f}, {s * .47f, .543f, z * 1.383f}, .155f, .148f, metal, 10,
                      Cromo);
            }
        m.roundBox({0, .36f, -1.454f}, {1.851f, .114f, .165f}, .067f, metal, Cromo);
    } else {
        m.belt({.22f, .841f, 2.47f, .044f, .325f}, {.666f, 1.555f, 3.027f, -.132f, .319f}, stripe, Pintura);
        m.belt({.581f, 1.543f, 2.934f, -.115f, .39f}, {.751f, 1.601f, 3.04f, -.157f, .404f}, c, Pintura, 1,
               false);
        for (float s : {-1.f, 1.f}) {
            m.tri({0, .79f, -1.926f}, {s * .78f, .75f, -.57f}, {0, .78f, -.57f}, c, Pintura);
            m.tri({s * .655f, .544f, 1.113f}, {s * .848f, 1.217f, 1.261f}, {s * .804f, .61f, .244f}, c,
                  Pintura);
            m.rod({s * .791f, .544f, -.571f}, {s * .819f, .542f, .501f}, .056f, .062f, stripe, 8);
        }
        m.roundBox({0, .789f, 1.039f}, {.73f, .422f, .646f}, .128f, trim);
        for (int j = 0; j < 3; j++)
            m.box({0, .767f + j * .07f, 1.376f}, {.533f, .029f, .043f}, metal);
    }
    // Alerones, ópticas, placa y motores.
    if (type == 0 || type == 2) {
        float h = type == 2 ? 1.043f : .944f;
        for (float s : {-1.f, 1.f}) {
            m.rod({s * .42f, .51f, 1.04f}, {s * .483f, h, 1.146f}, .049f, .043f, trim, 6);
            m.box({s * .918f, h, 1.18f}, {.047f, .202f, .423f}, dark, Pintura);
        }
        m.roundBox({0, h, 1.177f}, {1.838f, .105f, .364f}, .049f, c, Pintura);
        m.box({0, h + .056f, 1.219f}, {1.777f, .016f, .085f}, stripe);
        m.label({0, h, 1.36f}, "ALMERÍA", .072f, .713f, white);
    }
    for (float s : {-1.f, 1.f}) {
        if (type == 4 || type == 3)
            m.rod({s * .499f, .60f, -1.375f}, {s * .499f, .60f, -1.425f}, .128f, .122f, light, 10, Luz);
        else if (type != 1 && type != 2)
            m.roundBox({s * .463f, .52f, -1.304f}, {.26f, .11f, .097f}, .028f, light, Luz);
        m.roundBox({s * .532f, .585f, 1.338f}, {.292f, .146f, .09f}, .037f, trim);
        m.roundBox({s * .532f, .586f, 1.386f}, {.233f, .091f, .035f}, .012f, a.brake ? 0xffbf55 : 0xff3048,
                   Luz);
        exhaust(m, {s * .611f, .321f, 1.446f}, type == 2 ? .115f : .099f, a);
    }
    m.roundBox({0, .299f, 1.303f}, {1.63f, .146f, .205f}, .077f, trim);
    if (type != 3) {
        m.roundBox({0, .528f, 1.43f}, {.663f, .221f, .042f}, .014f, trim);
        m.face({0, .531f, 1.457f}, .594f, .166f, white, Luz);
        m.label({0, .528f, 1.462f}, drivers[id].name, .121f, .545f, trim);
    }
    if (!a.simple) {
        m.rod({0, .554f, -.613f}, {0, .911f, -.349f}, .048f, .047f, trim);
        m.pose = body.moved({0, .933f, -.343f}).pitch(-.47f).roll(-a.turn * .5f);
        torus(m, {}, .242f, .036f, trim, 13, Goma);
        m.box({0, 0, 0}, {.484f, .04f, .05f}, metal, Cromo);
        m.cylinder({}, .059f, .073f, c);
        m.pose = body;
    }
    driver(m, id, a);
    m.reduced = before;
    m.tiny = 0;
    m.pose = base;
}
} // namespace kart
