#pragma once
#include "modelos.h"
namespace kart {
struct Piece {
    Mesh mesh;
    V center{};
    float extent = 0;
};
struct Scene {
    vector<Piece> scenes;
    float theme = 0;
    int id = -1;
    Mesh& piece(V center = {}, float extent = 0) {
        scenes.emplace_back();
        auto& s = scenes.back();
        s.center = center;
        s.extent = extent;
        s.mesh.apart = true;
        return s.mesh;
    }
    void create(const Track& track);
};
void city(Scene&, const Track&);
void attractions(Mesh&, const Track&, float, V3 eye);
} // namespace kart
