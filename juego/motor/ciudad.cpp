#include "ciudad.h"
namespace kart {
void palm(Mesh& m, float h, int var) {
    Pose base = m.pose;
    m.pose = base.scaled(h / 7.f).yaw(var * 1.791f);
    V3 crown = {.16f + .13f * (var % 3), 7, 0};
    m.rod({0, -1.34f, 0}, crown, .272f, .167f, 0x96603b, 7);
    for (int j = 0; j < 6; j++) {
        V3 p = crown * ((j + 3) * .108f);
        m.rod(p - Y * .043f, p + Y * .077f, .22f, .231f, 0xb27648, 6);
    }
    for (int j = 0; j < 12; j++) {
        float a = j * 2.39f, reach = j < 7 ? 3.11f : 2.182f;
        V3 u = at(fwd(a)), v = at(fwd(a).right());
        V3 tip = crown + u * reach - Y * ((j < 7 ? 1.79f : .022f) + sinf(j * 3.1f) * .51f);
        V3 elbow = crown + u * (reach * .52f) + Y * (j < 7 ? .336f : 1.04f);
        Color c = j < 7 ? 0x139564 : 0x55be4b;
        for (float s : {-1.f, 1.f}) {
            V3 q = elbow + v * (.582f * s) - Y * .246f;
            m.tri(crown, elbow, q, s > 0 ? c : tint(c, .9f));
            m.tri(elbow, q, tip, s > 0 ? tint(c, .93f) : c);
            if (j < 7)
                m.tri(mix(q, tip, .11f), mix(q, tip, .41f), tip + v * (.185f * s), 0x19874f);
        }
    }
    m.ball(crown - Y * .39f, {.484f, .466f, .461f}, 0x937033, 6, 3);
    m.pose = base;
}
void boat(Mesh& m, Color color, bool mast) {
    m.belt({0, 2.4f, 6, 0, .91f}, {1.2f, 3.54f, 8, 0, 1.56f}, color, Mate, .62f);
    m.belt({1.09f, 3.54f, 8, 0, 1.56f}, {1.37f, 3.62f, 8.17f, 0, 1.57f}, white);
    m.roundBox({0, 1.586f, .44f}, {2.36f, .56f, 3.45f}, .155f, 0xf5ebd7);
    if (mast) {
        m.cylinder({0, 5.48f, 0}, .081f, 9.3f, 0x343f58);
        m.tri({0, 9.936f, 0}, {.097f, 2.59f, -3.213f}, {.097f, 2.59f, 0}, white);
        m.tri({0, 9.23f, .22f}, {.02f, 2.38f, .28f}, {.067f, 2.38f, 3.38f}, color);
        m.tri({0, 9.93f, 0}, {0, 10.698f, 0}, {.083f, 10.27f, 1.358f}, 0xf94728);
    } else {
        m.roundBox({0, 2.251f, .199f}, {1.97f, .84f, 1.583f}, .152f, 0x3e8599, Cristal);
        m.roundBox({0, 2.761f, .199f}, {2.19f, .17f, 1.79f}, .135f, white);
    }
}
namespace city3d {
Sample Town::nearest(V p, float* dist) const {
    int best = 0;
    float r = 1e9f;
    for (int j = 0; j < int(t.samples.size()); j += 4) {
        float d = (p - t.samples[j].p.flat()).len2();
        if (d < r) {
            best = j;
            r = d;
        }
    }
    if (dist)
        *dist = sqrtf(r);
    return t.samples[best];
}
bool Town::open(V center, float r) const {
    for (auto lot : lots)
        if ((center - lot.center).len2() < sq(lot.r + r))
            return false;
    float dist = 0;
    nearest(center, &dist);
    if (dist < r + t.half + 2.6f)
        return false;
    if ((center - t.get(t.shortcut.center).p.flat()).len() < 60 && dist < r + t.half + 8)
        return false;
    return true;
}
Mesh& Town::atSite(V3 pos, float radius, float angle) {
    lots.push_back({pos.flat(), radius});
    auto& m = land.piece(pos.flat(), radius + 12);
    m.pose = Pose{pos}.yaw(angle * DEG);
    return m;
}
Mesh& Town::byRoad(float frac, float d, float radius, float angle) {
    auto s = t.get(frac * t.length);
    return atSite(s.pos(d), radius, s.yaw / DEG + (d < 0 ? -90 : 90) + angle);
}
void flag(Mesh& m, V3 p, float h, Color c) {
    m.rod(p, p + Y * h, .073f, .062f, iron, 6);
    m.tri(p + Y * h, p + Y * (h - 1.11f), p + V3{1.96f, h - .428f, .276f}, c, Luz);
}
void cypress(Mesh& m, V3 p, float h) {
    m.rod(p - Y * 2, p + Y * (h * .7f), h * .052f, h * .029f, wood, 6);
    m.ball(p + Y * (h * .57f), {.112f * h, .448f * h, .118f * h}, 0x287857, 8, 5);
    m.rod(p + Y * (h * .51f), p + Y * h, h * .116f, .046f, 0x3a9660, 8);
}
void lamp(Mesh& m, V3 p, bool lit, bool old) {
    float h = old ? 3.81f : 5.09f;
    m.rod(p, p + Y * h, .082f, .056f, iron, 7);
    m.rod(p, p + Y * .62f, .209f, .122f, iron, 7);
    V3 u = p + Y * h;
    if (old) {
        m.rod(u - Y * .08f, u + Y * .48f, .19f, .276f, 0xffdf7c, 5, Luz);
        m.rod(u + Y * .471f, u + Y * .782f, .379f, .065f, iron, 6);
    } else {
        m.box(u + Z * .56f, {.14f, .145f, 1.221f}, iron);
        m.box(u + Z * 1.11f, {.619f, .17f, 1.13f}, 0x405278);
        m.box(u + Z * 1.11f - Y * .116f, {.559f, .081f, 1.01f}, lit ? 0xffe890 : white, Luz);
    }
}
void fountain(Mesh& m, V3 p, float r) {
    m.cylinder(p, r, .779f, cream, 20);
    m.cylinder(p + Y * .409f, r * .898f, .083f, 0x45dafa, 20, Luz);
    m.rod(p, p + Y * (r * .694f), r * .185f, r * .092f, stone, 10);
    m.rod(p + Y * (r * .561f), p + Y * (r * .715f), r * .151f, r * .51f, cream, 15);
    m.ball(p + Y * r * .841f, {r * .139f, r * .162f, r * .143f}, 0xfbbe29, 10, 6, Oro);
    for (int j = 0; j < 10; j++) {
        V3 d = at(fwd(TAU * j / 10));
        V3 prev = p + Y * (.731f * r);
        for (int k = 1; k <= 7; k++) {
            float s = k / 7.f;
            V3 q = p + Y * ((.74f + .74f * s - 1.39f * s * s) * r + .48f * s) + d * (s * r * .813f);
            m.rod(prev, q, .043f, .044f, 0x9dfaff, 4, Luz, false);
            prev = q;
        }
    }
}
void arch(Mesh& m, V3 p, float w, float h, float depth, Color col, int n) {
    // Hueco real de medio punto, dejando pasar la cámara y los vehículos.
    float r = w * .5f;
    float y = h - r;
    for (float side : {-1.f, 1.f})
        m.box(p + V3{side * .552f * w, y * .5f, 0}, {w * .105f, y, depth}, col);
    for (int j = 0; j < n; j++) {
        float a = PI * j / n, b = PI * (j + 1) / n;
        V3 va = {cosf(a), sinf(a), 0}, vb = {cosf(b), sinf(b), 0};
        V3 d = Z * (depth * .5f), q = p + Y * y;
        V3 a0 = q + va * r, b0 = q + vb * r, a1 = q + va * (r * 1.21f), b1 = q + vb * (r * 1.21f);
        m.quad(a0 - d, a0 + d, b0 + d, b0 - d, tint(col, .72f));
        m.quad(a1 - d, b1 - d, b1 + d, a1 + d, col);
        for (float s : {-1.f, 1.f})
            m.quad(a0 + d * s, a1 + d * s, b1 + d * s, b0 + d * s, j % 2 ? col : tint(col, .958f));
    }
}
void window(Mesh& m, V3 p, float w, float h, bool balcony, Color frame, Color glass) {
    m.face(p, w + .21f, h + .24f, frame);
    m.face(p + Z * .017f, w, h, glass, Cristal);
    m.face(p + Z * .034f, .064f, h, frame);
    m.face(p + Y * (h * .279f) + Z * .034f, w, .063f, frame);
    if (balcony) {
        auto b = p - Y * (h * .5f);
        m.box(b + Z * .316f, {w + .53f, .171f, .728f}, frame);
        m.box(b + V3{0, .823f, .66f}, {w + .373f, .119f, .093f}, iron);
        for (int k = 0; k < 6; k++)
            m.face(b + V3{(w + .32f) * (k * .2f - .5f), .438f, .663f}, .073f, .759f, iron);
    }
}
void clockFace(Mesh& m, V3 p, float r) {
    m.rod(p - Z * .016f, p + Z * .096f, r, r, iron, 16);
    m.rod(p + Z * .098f, p + Z * .125f, r * .864f, r * .864f, white, 16, Luz);
    m.rod(p + Z * .147f, p + V3{.541f * r, .42f * r, .147f}, r * .064f, r * .055f, iron, 6);
    m.rod(p + Z * .148f, p + V3{-.371f * r, .204f * r, .149f}, r * .062f, r * .079f, iron, 6);
}
void dome(Mesh& m, V3 p, float r, Color color) {
    m.ball(p, {r, r * .823f, r}, color, 14, 9, Pintura);
    m.cylinder(p + Y * r * .911f, r * .044f, r * .605f, cream, 7);
    m.ball(p + Y * r * 1.19f, {r * .103f, r * .103f, r * .103f}, 0xfcc434, 8, 5, Oro);
}
void house(Mesh& m, float w, float h, float depth, Color col, int style, int index) {
    Pose begin = m.pose;
    bool old = style == 1, flat = style == 2;
    Color frame = old ? 0xfff0d7 : 0xfff8de;
    m.box({0, h * .5f - 3, 0}, {w, h + 6, depth}, col, Mate, .737f, false);
    m.box({0, h + .075f, 0}, {w + .426f, .294f, depth + .429f}, frame);
    if (old)
        m.box({0, h - .422f, 0}, {w + .283f, .166f, depth + .256f}, tint(col, .856f));
    if (flat && index % 2 == 0) {
        m.box({-w * .163f, h + 1.11f, -.21f * depth}, {w * .54f, 1.97f, depth * .429f}, tint(col, .934f));
        m.cylinder({w * .235f, h + .81f, 0}, .623f, 1.44f, cream, 9);
    }
    float z = depth * .5f;
    int cols = std::max(2, int(w / 2.95f)), floors = std::clamp(int(h / 3), 1, 10);
    float step = h / floors;
    Color shutters[] = {0x16859b, 0x2d99ca, 0x579777, 0x287295, 0x3f6395};
    for (int j = 1; j < floors; j++) {
        float y = (j + .487f) * step;
        if (!old && !flat)
            m.box({0, y - step * .476f, z}, {w + .012f, .177f, 1.24f}, frame);
        for (int k = 0; k < cols; k++) {
            float x = w * ((k + .5f) / cols - .5f);
            bool b = old && j < 3 && (j + index) % 2 == 1;
            window(m, {x, y, z + .03f}, old ? 1.217f : w / cols * .67f, old ? 2.061f : 1.728f, b, frame,
                   shutters[(index + k) % 5]);
            if (old)
                m.box({x, y + 1.199f, z + .127f}, {1.773f, .135f, .26f}, cream);
        }
        for (float side : {-1.f, 1.f}) {
            m.pose = begin.yaw(side * PI * .5f);
            for (int k = 0; k < 2; k++)
                m.face({(k - .5f) * depth * .435f, y, w * .5f + .018f}, 1.346f, 1.77f, 0x437a9b, Cristal);
            m.pose = begin;
        }
    }
    if (flat || index % 3 == 0) {
        m.face({-w * .201f, 1.273f, z + .032f}, 1.692f, 2.547f, shutters[index % 5]);
        m.face({-w * .212f, 1.327f, z + .051f}, 1.31f, 2.051f, tint(shutters[index % 5], .764f));
        window(m, {w * .205f, 1.67f, z + .031f}, 1.691f, 1.461f, false);
    } else {
        Color shade[] = {0xe54839, 0x19a395, 0xff9a28, 0xee4e76};
        m.face({0, 1.281f, z + .026f}, w * .86f, 2.76f, 0x194765, Cristal);
        for (int i = 1; i < cols; i++)
            m.face({w * (i / float(cols) - .5f), 1.31f, z + .047f}, .146f, 2.766f, cream);
        float pitch = .946f * w / 12;
        for (int i = 0; i < 12; i++) {
            float x = -.473f * w + i * pitch;
            Color c = i % 2 == 0 ? frame : shade[index % 4];
            m.quad({x, 2.891f, z}, {x + pitch, 2.891f, z}, {x + pitch, 2.498f, z + 1.17f},
                   {x, 2.498f, z + 1.17f}, c);
            m.face({x + pitch * .5f, 2.39f, z + 1.17f}, pitch, .223f, c);
        }
        if (h > 6.1f) {
            const char* names[] = {"CAFÉ", "HELADOS", "TAPAS", "PAN", "FLORES", "CHURROS", "LIBROS"};
            // Por delante de la cornisa, que desde la calle taparía la parte alta del nombre.
            const float front = z + (old ? .167f : .64f);
            m.face({0, 3.137f, front}, w * .775f, .682f, shutters[index % 5]);
            m.label({0, 3.124f, front + .023f}, names[index % 7], .473f, w * .68f, white);
        }
    }
}
} // namespace city3d
} // namespace kart
