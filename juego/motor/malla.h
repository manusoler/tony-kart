#pragma once
#include "base.h"
#include "../datos/glifos.h"

namespace kart {
enum Material : uint8_t {
    Mate,
    Luz,
    Cristal,
    Asfalto,
    Hierba,
    Mar,
    Texto,
    Lejano,
    Pintura,
    Arena,
    Nube,
    Sombra,
    Oro,
    Baldosa,
    Goma,
    Cromo,
    Roca,
    Linea,
    Espuma
};
struct Vert {
    V3 p;
    uint32_t color;
    int8_t nx, ny, nz, pad;
    uint16_t u, v;
};
static_assert(sizeof(Vert) == 24, "Disposición de los atributos");
struct Cover {
    int first, count;
    V3 center, half;
};
// Las piezas planas se emiten por las dos caras y las cerradas por una, para que el
// dibujo pueda descartar las caras traseras sin que desaparezca nada. Las pruebas lo
// apagan para comparar con la imagen sin descarte.
inline bool flatBothSides = true;
// Senos y cosenos de cada polígono regular, calculados una vez: los karts se generan enteros en
// cada fotograma y casi todo su coste estaba en repetirlos por vértice.
struct Circles {
    static constexpr int most = 48;
    struct Turn {
        array<float, most + 1> c, s;
    };
    // El segundo giro va adelantado un tercio de lado, para las filas impares de las esferas.
    array<array<Turn, 2>, most + 1> turns{};
    Circles() {
        for (int n = 1; n <= most; n++)
            for (int odd = 0; odd < 2; odd++)
                for (int i = 0; i <= n; i++) {
                    const float a = odd ? (TAU / n) * (i + .32f) : TAU * i / n;
                    turns[n][odd].c[i] = cosf(a);
                    turns[n][odd].s[i] = sinf(a);
                }
    }
    static const Turn& of(int n, int odd = 0) {
        static const Circles all;
        return all.turns[n][odd];
    }
};
struct Mesh {
    vector<Vert> vertices;
    vector<uint32_t> indices;
    // Con «apart», los rótulos van a una lista propia que el dibujo coloca tras los demás
    // triángulos: así lo opaco se pinta con un sombreador sin descartes.
    vector<uint32_t> texts;
    bool apart = false;
    bool reduced = false;
    // Opacidad del conjunto, de 0 a 1. Solo la usa el fantasma.
    float veil = 1;
    // Tamaño por debajo del cual un volumen no se emite: para modelos lejanos de pocos píxeles.
    float tiny = 0;
    // Mayor que cero mientras se construye un volumen cerrado.
    int solid = 0;
    // Al terminar un volumen convexo, sus caras quedan mirando hacia fuera aunque la
    // pose esté reflejada o las medidas sean negativas.
    struct Closed {
        Mesh& mesh;
        bool on;
        size_t first;
        V3 inside;
        Closed(Mesh& m, V3 center, bool closed = true)
            : mesh(m), on(closed), first(m.indices.size()), inside(m.pose(center)) {
            mesh.solid += on;
        }
        ~Closed() {
            if (!on)
                return;
            mesh.solid--;
            mesh.outward(first, inside);
        }
    };
    void outward(size_t first, V3 inside) {
        for (size_t t = first; t + 2 < indices.size(); t += 3) {
            V3 a = vertices[indices[t]].p, b = vertices[indices[t + 1]].p, c = vertices[indices[t + 2]].p;
            V3 n = cross(b - a, c - a);
            if (dot(n, n) < 1e-12f)
                continue;
            if (dot(n, a - inside) < 0)
                for (size_t k = first; k + 2 < indices.size(); k += 3)
                    std::swap(indices[k + 1], indices[k + 2]);
            return;
        }
    }
    // Elementos elevados que se pueden volver translúcidos si se interponen en la vista.
    vector<Cover> covers;
    void cover(int first, V3 center, V3 half) {
        if (int(indices.size()) > first)
            covers.push_back({first, int(indices.size()) - first, center, half});
    }
    Pose pose{};
    void clear() {
        reduced = false;
        tiny = 0;
        covers.clear();
        vertices.clear();
        indices.clear();
        texts.clear();
        pose = {};
    }
    void free() {
        vector<Cover>().swap(covers);
        vector<Vert>().swap(vertices);
        vector<uint32_t>().swap(indices);
        vector<uint32_t>().swap(texts);
        pose = {};
    }
    void vertex(V3 p, V3 n, Color c, Material m, float u = 0, float v = 0) {
        vertices.push_back({p, pack(c, m), int8_t(n.x * 126.9f), int8_t(n.y * 126.9f), int8_t(n.z * 126.9f),
                            0, uint16_t(u * 65535.f + .5f), uint16_t(v * 65535.f + .5f)});
    }
    void tri(V3 a, V3 b, V3 c, Color col, Material m = Mate) {
        placed(pose(a), pose(b), pose(c), pack(col, m));
    }
    // Un triángulo con los puntos ya colocados y el color empaquetado.
    void placed(V3 a, V3 b, V3 c, uint32_t color) {
        auto n = cross(b - a, c - a).unit();
        const uint32_t i = uint32_t(vertices.size());
        const int8_t x = int8_t(n.x * 126.9f), y = int8_t(n.y * 126.9f), z = int8_t(n.z * 126.9f);
        const Vert corners[] = {
            {a, color, x, y, z, 0, 0, 0}, {b, color, x, y, z, 0, 0, 0}, {c, color, x, y, z, 0, 0, 0}};
        vertices.insert(vertices.end(), corners, corners + 3);
        indices.insert(indices.end(), {i, i + 1, i + 2});
        if (!solid && flatBothSides)
            indices.insert(indices.end(), {i, i + 2, i + 1});
    }
    void quadGrad(V3 a, V3 b, V3 c, V3 d, Color ca, Color cb, Color cc, Color cd, Material m = Mate) {
        a = pose(a);
        b = pose(b);
        c = pose(c);
        d = pose(d);
        auto n = cross(b - a, d - a).unit();
        const uint32_t i = uint32_t(vertices.size());
        const int8_t x = int8_t(n.x * 126.9f), y = int8_t(n.y * 126.9f), z = int8_t(n.z * 126.9f);
        const Vert corners[] = {{a, pack(ca, m), x, y, z, 0, 0, 65535},
                                {b, pack(cb, m), x, y, z, 0, 65535, 65535},
                                {c, pack(cc, m), x, y, z, 0, 65535, 0},
                                {d, pack(cd, m), x, y, z, 0, 0, 0}};
        vertices.insert(vertices.end(), corners, corners + 4);
        indices.insert(indices.end(), {i, i + 1, i + 2, i, i + 2, i + 3});
        if (!solid && flatBothSides)
            indices.insert(indices.end(), {i, i + 2, i + 1, i, i + 3, i + 2});
    }
    void quad(V3 a, V3 b, V3 c, V3 d, Color col, Material m = Mate) {
        quadGrad(a, b, c, d, col, col, col, col, m);
    }
    void ground(V3 p, float w, float l, Color c, Material m = Mate) {
        V3 x = X * (w * .5f), z = Z * (l * .5f);
        quad(p - x + z, p + x + z, p + x - z, p - x - z, c, m);
    }
    void face(V3 p, float w, float h, Color c, Material m = Mate) {
        V3 x = X * (w * .5f), y = Y * (h * .5f);
        quad(p - x - y, p + x - y, p + x + y, p - x + y, c, m);
    }
    void box(V3 p, V3 s, Color c, Material m = Mate, float ao = 1, bool bottom = true) {
        if (std::max({s.x, s.y, s.z}) < tiny)
            return;
        Closed volume(*this, p);
        V3 dx = X * (s.x * .5f), dy = Y * (s.y * .5f), dz = Z * (s.z * .5f);
        Color lo = ao == 1 ? c : tint(c, ao);
        V3 a = p - dx - dz, b = p - dx + dz, d = p + dx - dz, e = p + dx + dz;
        quad(b + dy, e + dy, d + dy, a + dy, c, m);
        quadGrad(b - dy, e - dy, e + dy, b + dy, lo, lo, c, c, m);
        quadGrad(d - dy, a - dy, a + dy, d + dy, lo, lo, c, c, m);
        quadGrad(a - dy, b - dy, b + dy, a + dy, lo, lo, c, c, m);
        quadGrad(e - dy, d - dy, d + dy, e + dy, lo, lo, c, c, m);
        if (bottom)
            quad(a - dy, d - dy, e - dy, b - dy, lo, m);
    }
    void rod(V3 a, V3 b, float ra, float rb, Color c, int sides = 8, Material mat = Mate, bool caps = true,
             float ao = 1) {
        if (std::max(ra, rb) * 2 < tiny * .7f)
            return;
        Closed volume(*this, (a + b) * .5f, caps);
        // Las piezas gruesas, como las ruedas, conservan los lados hasta que el kart está lejos.
        if (reduced)
            sides = std::min(sides, tiny > .25f ? 4 : std::max(ra, rb) >= .2f && tiny < .1f ? 8 : 6);
        sides = std::min(sides, Circles::most);
        const auto& turn = Circles::of(sides);
        V3 axis = (b - a).unit(), u = cross(fabsf(axis.y) > .96f ? Z : Y, axis).unit(), v = cross(axis, u);
        V3 prev = u;
        Color lo = ao == 1 ? c : tint(c, ao);
        // Las tapas son planas. Un abanico de índices permite compartir centro y perímetro.
        V3 normal{};
        uint32_t first = uint32_t(vertices.size()), upper = 0, lower = 0;
        if (caps) {
            normal = pose.vec(axis).unit();
            vertex(pose(a), -normal, lo, mat);
            vertex(pose(b), normal, c, mat);
            lower = first + 2;
            upper = first + 3;
            vertex(pose(a + u * ra), -normal, lo, mat);
            if (rb > 0)
                vertex(pose(b + u * rb), normal, c, mat);
        }
        for (int i = 1; i <= sides; i++) {
            V3 next = i == sides ? u : u * turn.c[i] + v * turn.s[i];
            if (rb > .00005f)
                quadGrad(a + prev * ra, a + next * ra, b + next * rb, b + prev * rb, lo, lo, c, c, mat);
            else
                tri(a + prev * ra, a + next * ra, b, c, mat);
            if (caps) {
                uint32_t end = i == sides ? first + 2 : uint32_t(vertices.size());
                if (i < sides) {
                    vertex(pose(a + next * ra), -normal, lo, mat);
                    if (rb > 0)
                        vertex(pose(b + next * rb), normal, c, mat);
                }
                indices.insert(indices.end(), {first, end, lower});
                if (rb > 0)
                    indices.insert(indices.end(), {first + 1, upper, end + 1});
                lower = end;
                upper = end + 1;
            }
            prev = next;
        }
    }
    void cylinder(V3 p, float r, float h, Color c, int n = 10, Material mat = Mate) {
        rod(p - Y * (h * .5f), p + Y * (h * .5f), r, r, c, n, mat);
    }
    void ball(V3 p, V3 radius, Color col, int n = 8, int rings = 5, Material mat = Mate, float ao = .89f) {
        if (std::max({radius.x, radius.y, radius.z}) * 2 < tiny)
            return;
        Closed volume(*this, p);
        if (reduced) {
            // Las esferas grandes de una carrocería conservan su forma en el modelo intermedio.
            const bool big = tiny < .1f && std::max({radius.x, radius.y, radius.z}) >= .4f;
            n = std::min(n, tiny > .1f ? 5 : big ? 10 : 7);
            rings = std::min(rings, tiny > .1f ? 3 : big ? 5 : 4);
        }
        n = std::min(n, Circles::most);
        // Cada punto lo comparten hasta seis triángulos: se coloca una vez por fila.
        using Row = array<V3, Circles::most + 1>;
        Row rows[2];
        auto fill = [&](Row& row, int j) {
            const float phi = PI * (float(j) / rings - .5f), wide = cosf(phi), high = sinf(phi);
            const auto& turn = Circles::of(n, j % 2);
            for (int i = 0; i <= n; i++)
                row[i] =
                    pose(p + V3{radius.x * turn.c[i] * wide, radius.y * high, -radius.z * turn.s[i] * wide});
        };
        fill(rows[0], 0);
        for (int j = 0; j < rings; j++) {
            const uint32_t c = pack(tint(col, mix(ao, 1, sat((j + .5f) * 1.6f / rings))), mat);
            const Row &low = rows[j % 2], &top = rows[(j + 1) % 2];
            fill(rows[(j + 1) % 2], j + 1);
            for (int i = 0; i < n; i++) {
                const V3 a = low[i], b = low[i + 1], d = top[i], e = top[i + 1];
                if (!j)
                    placed(a, e, d, c);
                else if (j == rings - 1)
                    placed(a, b, d, c);
                else if (j % 2) {
                    placed(a, b, e, c);
                    placed(a, e, d, c);
                } else {
                    placed(a, b, d, c);
                    placed(b, e, d, c);
                }
            }
        }
    }
    // Perfil de una carrocería, con esquinas recortadas.
    struct Ring {
        float y, w, l, z, r;
    };
    using Loop = array<V3, 8>;
    static Loop ring(Ring t) {
        float x = t.w * .5f, b = t.z + t.l * .5f, f = t.z - t.l * .5f, r = t.r, y = t.y;
        return {{{-x + r, y, b},
                 {x - r, y, b},
                 {x, y, b - r},
                 {x, y, f + r},
                 {x - r, y, f},
                 {-x + r, y, f},
                 {-x, y, f + r},
                 {-x, y, b - r}}};
    }
    void belt(Ring low, Ring high, Color col, Material mat = Mate, float ao = 1, bool top = true,
              bool bottom = false) {
        auto a = ring(low), b = ring(high);
        Color lo = tint(col, ao);
        for (int i = 0; i < 8; i++) {
            int j = (i + 1) & 7;
            quadGrad(a[i], a[j], b[j], b[i], lo, lo, col, col, mat);
            if (top)
                tri({0, high.y, high.z}, b[i], b[j], col, mat);
            if (bottom)
                tri({0, low.y, low.z}, a[j], a[i], lo, mat);
        }
    }
    // Con «bottom» se cierra por debajo: hace falta si la pieza se ve desde abajo.
    void roundBox(V3 p, V3 s, float r, Color col, Material m = Mate, float ao = 1, bool bottom = false) {
        Closed volume(*this, p);
        Pose keep = pose;
        pose = pose.moved(p);
        belt({-s.y * .5f, s.x, s.z, 0, r}, {s.y * .5f, s.x, s.z, 0, r}, col, m, ao, true, bottom);
        pose = keep;
    }
    void label(V3 center, const char* text, float height, float maxW, Color col) {
        if (tiny > 0)
            return;
        float width = 0;
        for (auto p = text; *p;)
            width += glyph[letter(p)].adv;
        if (!width)
            return;
        float k = std::min(height / 52.f, maxW / width);
        V3 cursor = center - X * (k * width * .5f) - Y * (26 * k);
        auto n = pose.z.unit();
        for (auto p = text; *p;) {
            auto g = glyph[letter(p)];
            V3 o = cursor + X * (k * g.l) - Y * (k * g.t);
            V3 dx = X * (k * g.w), dy = Y * (k * g.h);
            float u = g.x / 2048.f, v = g.y / 1024.f, r = (g.x + g.w) / 2048.f, b = (g.y + g.h) / 1024.f;
            uint32_t i = vertices.size();
            vertex(pose(o - dy), n, col, Texto, u, b);
            vertex(pose(o + dx - dy), n, col, Texto, r, b);
            vertex(pose(o + dx), n, col, Texto, r, v);
            vertex(pose(o), n, col, Texto, u, v);
            auto& list = apart ? texts : indices;
            list.insert(list.end(), {i, i + 1, i + 2, i, i + 2, i + 3});
            cursor += dx + X * (k * (g.adv - g.w));
        }
    }
};
} // namespace kart
