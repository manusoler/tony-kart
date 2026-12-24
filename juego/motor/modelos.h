#pragma once
#include "carrera.h"
#include "malla.h"
namespace kart {
struct Motion {
    float time = 0, turn = 0, spin = 0, lean = 0, boost = 0, cheer = 0, air = 0, speed = 0, brake = 0;
    bool simple = false;
    // Con el modelo simple: tamaño mínimo de pieza que se dibuja, según la distancia.
    float tiny = 0;
};
void driver(Mesh&, int id, const Motion& a);
void vehicle(Mesh&, int id, int car, int finish, const Motion&);
void star3(Mesh&, V3 p, float radius, Color c, Material kind = Luz, int points = 5);
void emblem(Mesh&, V3 p, float size, Color c);
void palm(Mesh&, float h, int variant = 0);
void agave(Mesh&, V3 p, float radius, bool bloom, float time = 0);
void boat(Mesh&, Color hull, bool mast);
void torus(Mesh&, V3 p, float r, float w, Color c, int n = 14, Material mat = Luz);
} // namespace kart
