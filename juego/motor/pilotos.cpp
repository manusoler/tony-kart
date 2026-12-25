#include "modelos.h"
namespace kart {
void star3(Mesh& m, V3 p, float r, Color c, Material mat, int n) {
    V3 prev = p + Y * r;
    for (int j = 1; j <= n * 2; ++j) {
        auto v = fwd(PI * j / n);
        V3 next = p + V3{v.x, -v.z, 0} * (r * (j % 2 ? .54f : 1));
        m.tri(p + Z * (r * .19f), prev, next, j % 2 ? c : tint(c, .87f), mat);
        m.tri(p - Z * (r * .19f), prev, next, j % 2 ? c : tint(c, .87f), mat);
        prev = next;
    }
}
void torus(Mesh& m, V3 p, float r, float w, Color c, int n, Material mat) {
    V3 prev = p + Y * r;
    for (int j = 1; j <= n; j++) {
        float a = j * TAU / n;
        V3 next = p + V3{sinf(a), cosf(a), 0} * r;
        m.rod(prev, next, w, w, c, 5, mat, false);
        prev = next;
    }
}
void emblem(Mesh& m, V3 p, float h, Color c) {
    // Silueta del Indalo sobre el dorsal del piloto.
    auto line = [&](float x, float y, float a, float b) {
        m.rod(p + V3{x, y, 0} * h, p + V3{a, b, 0} * h, .055f * h, .055f * h, c, 6, Luz);
    };
    line(0, -.14f, 0, .26f);
    m.ball(p + Y * (.3f * h), {.096f * h, .096f * h, .07f * h}, c, 8, 4, Luz);
    line(-.46f, .175f, .46f, .175f);
    for (float side : {-1.f, 1.f})
        line(0, -.08f, side * .35f, -.46f);
    for (int i = 0; i < 10; i++) {
        float a = PI * i / 10, b = PI * (i + 1) / 10;
        line(cosf(a) * .46f, .175f + sinf(a) * .38f, cosf(b) * .46f, .175f + sinf(b) * .38f);
    }
}
void agave(Mesh& m, V3 p, float r, bool bloom, float time) {
    for (int j = 0; j < 15; j++) {
        float t = TAU * (j * .381966f) + .13f;
        V3 dir = at(fwd(t)), side = at(fwd(t).right());
        float up = .33f + (j / 5) * .51f;
        float reach = (1.03f - (j / 5) * .265f);
        V3 base = p + dir * (r * .056f), mid = p + (dir * (reach * .5f) + Y * (up * .62f)) * r;
        V3 tip = p + (dir * reach + Y * (up + .04f * sinf(j * 3.f + time * 3))) * r;
        V3 a = mid - side * (r * .198f), b = mid + side * (r * .198f),
           c = mid + Y * (.119f * r) - dir * (.094f * r);
        Color leaf = j % 3 == 0 ? 0x269889 : j % 3 == 1 ? 0x4ab79a : 0x398d84;
        m.tri(base, a, c, leaf);
        m.tri(base, b, c, tint(leaf, .85f));
        m.tri(c, a, tip, 0x63d5a5);
        m.tri(c, b, tip, leaf);
        m.tri(base, a, tip, 0x167465);
        m.tri(base, b, tip, 0x328c7f);
        m.tri(a, tip, mix(a, c, .105f), 0xc7ee76, Luz);
        m.tri(b, tip, mix(b, c, .105f), 0xa7dd50, Luz);
        m.tri(mix(a, tip, .87f), tip, mix(b, tip, .87f), 0xc95b30);
    }
    if (!bloom)
        return;
    V3 t = p + V3{.1f * sinf(time * 3), 2.27f, 0} * r;
    m.rod(p, t, .067f * r, .035f * r, 0x749335, 7);
    for (int i = 0; i < 5; i++) {
        V3 a = mix(p, t, .53f + i * .108f);
        V3 b = a + X * ((i % 2 ? .45f : -.45f) * (1 - .18f * i) * r) + Y * (r * .19f);
        m.rod(a, b, .053f * r, .034f * r, 0x94bb2e, 6);
        for (int j = -1; j < 2; j++)
            m.ball(b + V3{j * .09f, .056f + (j ? 0 : .048f), j * .039f} * r, V3{.087f, .118f, .085f} * r,
                   j ? 0xffbe24 : 0xffe536, 6, 3, Luz);
    }
}
namespace {
void face(Mesh& m, int id, const Motion& a) {
    const Color suit = drivers[id].suit, trim = drivers[id].trim;
    constexpr Color skin[] = {0xffb77c, 0xa65a38, 0xc9794f, 0xffc28c, 0x6fd645, 0xfffdf2, 0x6be0ac, 0xe68846};
    constexpr Color hair[] = {0x59311f, 0x301f23, 0x582553, 0x532e23};
    constexpr Color dark = 0x291e32;
    int n = a.simple ? 8 : 14;
    m.ball({0, 0, 0}, {.46f, .44f, .448f}, skin[id], n, a.simple ? 5 : 9, Mate, .83f);
    if (id < 4) {
        m.ball({0, .088f, .063f}, {.486f, .444f, .453f}, hair[id], n, 7);
        for (int side : {-1, 1}) {
            m.ball({side * .427f, -.053f, -.057f}, {.089f, .116f, .083f}, skin[id], 8, 5);
            m.ball({side * .40f, .068f, -.181f}, {.072f, .154f, .073f}, hair[id], 7, 5);
        }
    }
    if (id == 0) {
        // Visera abierta, franjas y alas laterales del casco.
        m.ball({0, .162f, .088f}, {.54f, .452f, .523f}, suit, n, 8, Pintura);
        m.ball({0, -.05f, .186f}, {.50f, .327f, .364f}, suit, n, 7, Pintura);
        m.ball({0, .161f, .090f}, {.156f, .462f, .536f}, white, n, 7, Luz);
        m.ball({0, .204f, -.348f}, {.476f, .090f, .245f}, 0xb9162b, 12, 5, Pintura);
        m.ball({0, .243f, -.351f}, {.47f, .073f, .25f}, suit, 12, 5, Pintura);
        for (float side : {-1.f, 1.f}) {
            m.rod({side * .381f, .056f, .083f}, {side * .536f, .056f, .083f}, .187f, .16f, 0x243050, 10);
            m.rod({side * .501f, .066f, .081f}, {side * .556f, .066f, .081f}, .107f, .10f, trim, 9, Pintura);
            for (int j = 0; j < 2; j++)
                m.rod({side * .51f, .125f + j * .094f, .104f},
                      {side * (.66f - j * .065f), .21f + j * .142f, .442f}, .078f, .018f, trim, 5, Pintura);
        }
        m.face({0, .09f, .626f}, .328f, .18f, 0x182745);
        m.label({0, .09f, .632f}, "01", .125f, .274f, white);
    } else if (id == 1) {
        for (int j = 0; j < 10; j++) {
            auto d = fwd(j * TAU / 10);
            m.ball(at(d * .345f, .238f), {.16f, .144f, .155f}, 0x392020, 7, 5);
        }
        m.ball({0, .359f, 0}, {.51f, .28f, .49f}, suit, n, 7);
        m.ball({0, .328f, .386f}, {.44f, .067f, .313f}, trim, 12, 5, Pintura);
        m.ball({0, .633f, 0}, {.07f, .05f, .07f}, trim, 7, 4);
        for (float s : {-1.f, 1.f}) {
            m.rod({s * .395f, .014f, 0}, {s * .584f, .014f, 0}, .238f, .19f, 0x172b47, 10);
            m.rod({s * .523f, .014f, 0}, {s * .606f, .014f, 0}, .183f, .139f, trim, 10, Pintura);
        }
        star3(m, {0, .441f, .48f}, .124f, white);
    } else if (id == 2) {
        for (float s : {-1.f, 1.f}) {
            m.ball({s * .39f, .27f, .10f}, {.175f, .182f, .199f}, trim, 8, 5);
            m.ball({s * .51f, .364f, .109f}, {.267f, .298f, .27f}, 0xdb397a, 10, 7);
            m.ball({s * .548f, .428f, .141f}, {.226f, .217f, .222f}, 0xff6090, 9, 6);
            star3(m, {s * .516f, .344f, .381f}, .138f, trim);
            star3(m, {s * .523f, .368f, -.146f}, .135f, trim);
            m.ball({s * .17f, .268f, -.301f}, {.21f, .135f, .16f}, 0x702d5d, 9, 6);
            m.ball({s * .447f, -.156f, -.064f}, {.057f, .069f, .053f}, trim, 7, 4, Luz);
        }
        m.ball({0, .342f, 0}, {.448f, .205f, .459f}, 0xbc2976, 12, 6);
        m.rod({0, .362f, -.39f}, {0, .49f, -.4f}, .161f, .206f, trim, 6, Pintura);
        star3(m, {0, .5f, -.456f}, .126f, 0xffe967);
    } else if (id == 3) {
        for (int z = -1; z <= 1; z++)
            for (int x = -1; x <= 1; x++) {
                m.ball({x * .229f, .34f - .046f * abs(x), z * .256f}, {.199f, .208f, .217f},
                       x == z ? 0x6c3823 : 0x512e26, 8, 5);
            }
        m.cylinder({0, .192f, 0}, .492f, .126f, suit, 14);
        for (float s : {-1.f, 1.f}) {
            torus(m, {s * .178f, -.044f, -.44f}, .148f, .023f, 0x1c3852, 12, Mate);
            m.rod({s * .31f, -.044f, -.441f}, {s * .46f, .055f, 0}, .02f, .022f, 0x1c3852);
            m.rod({s * .441f, .036f, .011f}, {s * .543f, .044f, .017f}, .151f, .127f, trim, 10);
        }
        m.box({0, -.014f, -.439f}, {.094f, .045f, .037f}, 0x1c3852);
        m.roundBox({0, .19f, .496f}, {.294f, .133f, .058f}, .015f, trim);
        m.label({0, .192f, .527f}, "M", .097f, .18f, white);
    } else if (id == 4) {
        for (int j = 0; j < 6; j++) {
            float z = -.179f + j * .125f, y = .35f - .017f * j * j;
            m.rod({0, y, z}, {0, y + .254f, z + .104f}, .137f, .018f, j % 2 ? 0xa9e341 : 0xffbf32, 6);
        }
        m.ball({0, -.171f, -.293f}, {.441f, .207f, .239f}, 0xb7ec65, 12, 6);
        for (float s : {-1.f, 1.f}) {
            m.ball({s * .262f, .114f, -.23f}, {.245f, .237f, .22f}, 0x4ec443, 10, 6);
            m.ball({s * .262f, .13f, -.367f}, {.184f, .183f, .139f}, 0xfffacc, 10, 6);
            for (int j = 0; j < 3; j++)
                m.ball({s * (.28f - .052f * j), .137f - j * .156f, .296f + j * .048f}, {.079f, .071f, .073f},
                       j == 1 ? 0xffdf39 : 0x09a652, 7, 4);
        }
    } else if (id == 5) {
        m.ball({0, -.224f, -.433f}, {.246f, .108f, .247f}, 0xff9a22, 10, 5);
        m.ball({0, -.177f, -.45f}, {.225f, .076f, .257f}, 0xffcf21, 10, 5);
        m.cylinder({0, .375f, 0}, .373f, .148f, 0x134473, 12);
        m.rod({0, .414f, 0}, {0, .582f, 0}, .382f, .456f, white, 13);
        m.cylinder({0, .584f, 0}, .416f, .056f, white, 13);
        torus(m, {0, .426f, .39f}, .082f, .024f, 0xffab0b, 10);
        for (float s : {-1.f, 1.f})
            m.rod({s * .119f, .41f, .317f}, {s * .221f, .12f, .616f}, .077f, .018f, 0x1e4b85, 5);
    } else if (id == 6) {
        agave(m, {0, .156f, .091f}, .469f, true, a.time);
        for (float s : {-1.f, 1.f})
            m.ball({s * .44f, .01f, 0}, {.094f, .167f, .104f}, 0x169484, 8, 5);
        m.ball({0, -.012f, .28f}, {.41f, .327f, .195f}, 0x26a881, 9, 6);
        star3(m, {0, -.04f, .474f}, .161f, 0xfaff9a);
    } else {
        m.ball({0, .075f, .052f}, {.486f, .462f, .473f}, 0x9e4729, 13, 7);
        m.cylinder({0, .155f, 0}, .493f, .121f, 0xffc042, 13, Oro);
        for (float s : {-1.f, 1.f}) {
            m.rod({s * .36f, .134f, 0}, {s * .683f, .14f, 0}, .085f, .075f, 0xfee089, 8, Oro);
            m.ball({s * .669f, .142f, 0}, {.097f, .105f, .097f}, trim, 8, 5, Luz);
        }
        V3 prev{.661f, .14f, 0};
        for (int j = 1; j <= 16; j++) {
            float angle = PI * j / 16;
            V3 pt{.661f * cosf(angle), .14f + .61f * sinf(angle), 0};
            m.rod(prev, pt, .04f, .04f, trim, 6, Luz, false);
            prev = pt;
        }
        emblem(m, {0, 0, .531f}, .629f, 0xffef97);
        star3(m, {0, .162f, -.506f}, .109f, trim, Luz, 6);
    }
    if (a.simple)
        return;
    float blink = fmodf(a.time + id * .43f, 3.83f) < .108f ? .086f : 1;
    for (float s : {-1.f, 1.f}) {
        V3 p = id == 4 ? V3{s * .26f, .119f, -.479f} : V3{s * .171f, -.046f, -.412f};
        m.ball(p, {.070f, .091f * blink, .039f}, dark, 9, 6, Luz);
        if (blink > .5f) {
            m.ball(p + V3{-.016f, .035f, -.032f}, {.025f, .026f, .014f}, white, 7, 4, Luz);
            m.ball(p + V3{.019f, -.033f, -.033f}, {.012f, .011f, .008f}, white, 6, 3, Luz);
        }
        if (id != 4)
            m.ball({s * .272f, -.143f, -.336f}, {.068f, .032f, .017f}, id != 6 ? 0xff8a78 : 0xffd141, 8, 4);
    }
    if (id != 5)
        for (float s : {-1.f, 1.f}) {
            float z = id == 4 ? -.534f : -.404f;
            m.rod({0, -.21f, z}, {s * .086f, -.18f, z}, .014f, .011f, dark, 6, Luz);
        }
}
} // namespace
void driver(Mesh& m, int id, const Motion& a) {
    Pose base = m.pose;
    const auto& d = drivers[id];
    m.pose = base.moved({0, .715f, .164f}).roll(-a.lean * .18f).pitch(-.06f + a.air * .12f);
    Pose body = m.pose;
    m.rod({0, -.082f, 0}, {0, .421f, 0}, .273f, .304f, d.suit, 10);
    m.cylinder({0, .372f, 0}, .337f, .11f, d.trim, 10);
    m.ball({0, .416f, .191f}, {.246f, .116f, .166f}, d.trim, 9, 5);
    m.pose = body.moved({0, .806f + .016f * sinf(a.time * 3 + id) + .034f * a.cheer, 0})
                 .yaw(a.turn * .25f + .051f * sinf(a.time * 2.9f + id))
                 .roll(-.105f * a.lean + .064f * sinf(a.time * 4.4f) * a.cheer);
    face(m, id, a);
    m.pose = body;
    for (float side : {-1.f, 1.f}) {
        V3 arm{side * .26f, .274f, -.024f};
        V3 hand{side * .253f, .215f - side * a.turn * .116f, -.479f};
        if (a.cheer > 0) {
            float wave = sinf(a.time * 12 + id + side);
            V3 pose = hand;
            if (id == 1) // Bruno se lleva las manos a los auriculares.
                pose = {side * .583f, .831f + .035f * wave, -.104f};
            else if (id == 2) // Vega celebra con los dos puños.
                pose = {side * .612f, .893f + side * .19f * cosf(a.time * 10), -.289f};
            else if (id == 3 && side < 0)
                pose = {-.502f, .767f, -.33f};
            else if (id == 4 && side < 0)
                pose = {-.682f + .141f * wave, .69f, -.336f};
            else if (id == 5)
                pose = {side * .893f, .418f + .368f * sinf(a.time * 11), -.142f};
            else if (id == 7)
                pose = {side * .685f, .945f, .053f};
            else if (side > 0 && id != 3 && id != 4)
                pose = {.642f + .137f * wave, (id == 6 ? .714f : .91f) + .094f * cosf(a.time * 12), -.189f};
            hand = mix(hand, pose, a.cheer);
        }
        V3 elbow = mix(arm, hand, .53f) + V3{side * .157f, -.096f, .02f};
        m.rod(arm, elbow, .128f, .109f, d.suit, 8);
        m.rod(elbow, hand, .116f, .079f, id == 5 ? white : d.suit, 8);
        m.rod(mix(elbow, hand, .68f), hand, .11f, .114f, d.trim, 8);
        m.ball(hand, {.129f, .135f, .124f}, white, 8, 5);
    }
    if (id == 4) {
        V3 prev{0, -.105f, .17f};
        for (int i = 1; i <= 16; i++) {
            float t = i * .416f, r = .263f - .008f * i;
            V3 v{.214f + r * sinf(t), .163f - r * cosf(t) + .038f * sinf(a.time * 4),
                 .563f + .079f * sinf(a.time * 4)};
            m.rod(prev, v, .115f - .005f * i, .11f - .005f * i, i % 3 ? 0x68d327 : 0xd9ee45, 7);
            prev = v;
        }
    } else {
        m.rod({-.08f, .407f, .221f}, {-.292f + .085f * sinf(a.time * 7), .283f + .104f * a.speed, .714f},
              .085f, .064f, d.trim, 5);
    }
    m.pose = base;
}
} // namespace kart
