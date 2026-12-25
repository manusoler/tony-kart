    Pixel point(V p, Color c, int a = 255, float u = -1, float v = -1) {
        return {p.x, p.z, pack(c, a), u, v};
    }
    void tri(Pixel a, Pixel b, Pixel c) {
        out.points.push_back(a);
        out.points.push_back(b);
        out.points.push_back(c);
    }
    void tri(V a, V b, V c, Color col, int alpha = 255) {
        tri(point(a, col, alpha), point(b, col, alpha), point(c, col, alpha));
    }
    void quad(Pixel a, Pixel b, Pixel c, Pixel d) {
        tri(a, b, c);
        tri(a, c, d);
    }
    void rect(float x, float y, float w, float h, Color c, int alpha = 255) {
        float l = x - w * .5f, t = y - h * .5f, r = x + w * .5f, b = y + h * .5f;
        quad(point({l, t}, c, alpha), point({r, t}, c, alpha), point({r, b}, c, alpha),
             point({l, b}, c, alpha));
    }
    void gradient(float x, float y, float w, float h, Color c, int a, int b, bool horizontal = false) {
        float l = x - w * .5f, t = y - h * .5f, r = x + w * .5f, d = y + h * .5f;
        quad(point({l, t}, c, a), point({r, t}, c, horizontal ? b : a), point({r, d}, c, b),
             point({l, d}, c, horizontal ? a : b));
    }
    void disk(float x, float y, float r, Color c, int alpha = 255, int n = 0) {
        if (!n)
            n = std::clamp(int(r * .58f + 13), 12, 72);
        Pixel o = point({x, y}, c, alpha), prev = point({x + r, y}, c, alpha);
        for (int i = 1; i <= n; i++) {
            float a = TAU * i / n;
            auto next = point({x + cosf(a) * r, y + sinf(a) * r}, c, alpha);
            tri(o, prev, next);
            prev = next;
        }
    }
    void arc(float x, float y, float r, float w, float start, float end, Color c, int alpha = 255,
             int n = 0) {
        // Tramos de unas cuatro unidades: no se notan ni en pantallas de mucha resolución.
        if (!n)
            n = std::clamp(int(r * fabsf(end - start) * .25f), 30, 120);
        V p{x, y}, u = fwd(start);
        for (int i = 1; i <= n; i++) {
            V v = fwd(mix(start, end, float(i) / n));
            quad(point(p + u * (r - w * .5f), c, alpha), point(p + v * (r - w * .5f), c, alpha),
                 point(p + v * (r + w * .5f), c, alpha), point(p + u * (r + w * .5f), c, alpha));
            u = v;
        }
    }
    void line(V a, V b, float w, Color c, int alpha = 255, bool caps = true) {
        V v = (b - a).unit().right() * (w * .5f);
        quad(point(a + v, c, alpha), point(b + v, c, alpha), point(b - v, c, alpha), point(a - v, c, alpha));
        if (caps) {
            disk(a.x, a.z, w * .5f, c, alpha, 12);
            disk(b.x, b.z, w * .5f, c, alpha, 12);
        }
    }
    void round(float x, float y, float w, float h, float r, Color c, int alpha = 255, Color below = 0) {
        if (!(w > 0 && h > 0))
            return;
        r = std::min({w * .5f, h * .5f, r});
        if (!below)
            below = c;
        auto pix = [&](V a) {
            return point(a, c == below ? c : blend(c, below, sat((a.z - y) / h + .5f)), alpha);
        };
        auto center = pix({x, y});
        int n = std::clamp(int(r * .28f + 4), 4, 16);
        auto prev = pix({x - w * .5f + r, y - h * .5f});
        for (int j = 0; j < 4; j++) {
            V origin{x + (j == 0 || j == 1 ? 1 : -1) * (w * .5f - r),
                     y + (j == 1 || j == 2 ? 1 : -1) * (h * .5f - r)};
            for (int i = 0; i <= n; i++) {
                V a = origin + fwd((j + float(i) / n) * PI * .5f) * r;
                auto next = pix(a);
                tri(center, prev, next);
                prev = next;
            }
        }
    }
    void sprite(const Glyph& gl, float x, float y, float w, float h, Color c, Color bottom, int alpha = 255,
                float tilt = 0) {
        float u = gl.x / 2048.f, v = gl.y / 1024.f, r = (gl.x + gl.w) / 2048.f, b = (gl.y + gl.h) / 1024.f;
        quad(point({x + tilt, y}, c, alpha, u, v), point({x + w + tilt, y}, c, alpha, r, v),
             point({x + w, y + h}, bottom, alpha, r, b), point({x, y + h}, bottom, alpha, u, b));
    }
    // Con cifras fijas, todas ocupan lo que la más ancha: un cronómetro no baila al correr.
    float advance(const Glyph& gl, bool fixed) const {
        const char* digit = "0";
        const Glyph* zero = &glyph[letter(digit)];
        if (!fixed || &gl < zero || &gl > zero + 9)
            return gl.adv;
        float widest = 0;
        for (int j = 0; j < 10; j++)
            widest = std::max(widest, zero[j].adv);
        return widest;
    }
    float width(const char* txt, float size, bool fixed = false) {
        float total = 0;
        while (*txt)
            total += advance(glyph[letter(txt)], fixed);
        return total * size / 72.f;
    }
    void text(float x, float y, const char* txt, float size, Color c, float maxW = 2000, int alpha = 255,
              float align = .5f, bool fixed = false) {
        float w = width(txt, size, fixed);
        if (w <= 0)
            return;
        size *= std::min(1.f, maxW / w);
        float k = size / 72.f;
        x -= std::min(maxW, w) * align;
        y += size * .361f;
        while (*txt) {
            auto& gl = glyph[letter(txt)];
            const float cell = advance(gl, fixed);
            sprite(gl, x + (gl.l + (cell - gl.adv) * .5f) * k, y + gl.t * k, gl.w * k, gl.h * k, c, c, alpha);
            x += cell * k;
        }
    }
    void star2(float x, float y, float radius, Color color, float rot = 0) {
        for (int j = 0; j < 10; j++) {
            auto point = [&](int i) {
                return V{x, y} + fwd(rot + i * TAU / 10) * (radius * (i % 2 ? .542f : 1));
            };
            tri({x, y}, point(j), point(j + 1), color);
        }
    }
    void arrow(float x, float y, float angle, float size, Color color, float weight = .34f) {
        V top = V{x, y} + fwd(angle) * (size * .45f), b = fwd(angle).right() * (size * .782f),
          end = top - fwd(angle) * (size * .811f);
        line(end - b, top, size * weight, color);
        line(end + b, top, size * weight, color);
    }
    void navigation(float x, float y, float angle, float r, Color c) {
        V p{x, y}, d = fwd(angle), l = d.right();
        V a = p + d * r, b = p - d * (r * .727f);
        tri(a, b - l * (.731f * r), p - d * (r * .415f), c);
        tri(a, b + l * (.731f * r), p - d * (r * .415f), c);
    }
    void check(float x, float y, float r, Color c) {
        line({x - .56f * r, y - .014f * r}, {x - .121f * r, y + r * .427f}, r * .258f, c);
        line({x - .121f * r, y + r * .427f}, {x + r * .601f, y - r * .411f}, r * .258f, c);
    }
