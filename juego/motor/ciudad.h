#pragma once
#include "escenario.h"
namespace kart::city3d {
constexpr Color cream = 0xffedc7, stone = 0xe6b37a, wood = 0x9e5836, roof = 0xd55836, iron = 0x263953,
                blueGlass = 0x3780a5, ochre = 0xc9894d, seaBlue = 0x1662ad, leaf = 0x29986b;
struct Lot {
    V center;
    float r;
};
struct Town {
    Scene& land;
    const Track& t;
    int id;
    Random rnd;
    vector<Lot> lots;
    Town(Scene& scene, const Track& track)
        : land(scene), t(track), id(track.id), rnd{7373u + 601u * unsigned(track.id)} {}
    bool open(V center, float r) const;
    Sample nearest(V p, float* dist = nullptr) const;
    Mesh& atSite(V3 pos, float radius, float angle = 0);
    Mesh& byRoad(float frac, float d, float radius, float angle = 0);
    void hills();
    void streets();
    void docks();
    void oldTown();
};
void clockFace(Mesh&, V3 p, float r);
void arch(Mesh&, V3 p, float w, float h, float depth, Color col, int n = 10);
void window(Mesh&, V3 p, float w, float h, bool balcony, Color frame = cream, Color glass = blueGlass);
void tower(Mesh&, V3 p, float w, float h, Color c, bool circular = false);
void fountain(Mesh&, V3 p, float r);
void lamp(Mesh&, V3 p, bool lit, bool old = false);
void flag(Mesh&, V3 p, float h, Color c);
void house(Mesh&, float w, float h, float depth, Color col, int style, int index);
void dome(Mesh&, V3 p, float r, Color color);
void cypress(Mesh&, V3 p, float h);
void wheel3d(Mesh&, float time);
} // namespace kart::city3d
