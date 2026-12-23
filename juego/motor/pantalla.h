#pragma once
#include "base.h"
namespace kart {
// Coordenadas de pantalla en unidades virtuales. La escala se ajusta al dispositivo.
struct Screen {
    float w = 1280, h = 720, px = 1, L = 0, R = 1280, T = 0, B = 720;
    int width = 1280, height = 720;
    void size(int wn, int hn, int left = 0, int right = 0, int top = 0, int bottom = 0) {
        width = std::max(wn, 1);
        height = std::max(hn, 1);
        px = std::max(.01f, std::min((height - top - bottom) / 720.f, (width - left - right) / 1066.f));
        w = width / px;
        h = height / px;
        L = left / px;
        R = w - right / px;
        T = top / px;
        B = h - bottom / px;
    }
};
struct Pixel {
    float x, y;
    uint32_t color;
    float u, v;
};
struct Canvas {
    vector<Pixel> points;
};
} // namespace kart
