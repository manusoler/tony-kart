#pragma once
#include "escenario.h"
#include "pantalla.h"
#include <GLES3/gl3.h>

namespace kart {
struct Camera {
    V3 p, aim;
    float fov = 54;
    float aspect = 1.778f;
    V3 subject{};
    float guard = 0;
    // Altura de la calzada bajo el piloto: el recorte de primer plano no la toca.
    float floor = 0;
    float offset = 0;
    float tangent() const { return tanf(.5f * fov * DEG); }
    V3 front() const { return (aim - p).unit(); }
    V3 right() const { return cross(front(), Y).unit(); }
    bool project(V3 point, V& out, Screen s) const {
        auto d = point - p, f = front(), r = right(), up = cross(r, f);
        float z = dot(d, f);
        if (z <= .11f)
            return false;
        float half = s.h * .5f;
        out = {s.w * .5f * (1 + offset) + dot(r, d) * half / (tangent() * z),
               half - dot(up, d) * half / (tangent() * z)};
        return true;
    }
};
class Render {
    struct Batch {
        GLuint vao = 0, vbo = 0, ibo = 0;
        int n = 0;
        // Triángulos opacos; de «plain» a «n» van los rótulos.
        int plain = 0;
        void bind(const Mesh& m, bool dyn = false);
        void draw() const;
        void range(int start, int count) const;
    };
    // Altura máxima por celda de una sección de fondo: dice si algo suyo puede quedar entre
    // la cámara y el piloto, que es lo único que obliga a usar el sombreador con recorte.
    struct Heights {
        float x0 = 0, z0 = 0, cell = 4;
        int w = 0, h = 0;
        vector<float> top;
        void build(const Mesh& m, float minX, float minZ, float maxX, float maxZ);
        float above(V3 from, V3 to) const;
    };
    struct Part {
        Batch data;
        V center;
        float radius;
        vector<Cover> covers;
        Heights heights;
    };
    void measure(Scene& land);
    Batch moving, shades;
    vector<Part> parts;
    vector<const Batch*> lettered;
    GLuint map = 0, atlas = 0, portraits = 0, world = 0, solid = 0, sky = 0, shadow = 0, overlay = 0,
           hudVbo = 0, hudVao = 0;
    int shadowRes = 0;
    void lightMap();
    void makePortraits();

  public:
    // Las pruebas lo apagan para comparar la imagen con y sin descarte de caras.
    bool cullBack = true;
    // Las pruebas lo apagan para comparar con el sombreador único.
    bool twoShaders = true;
    float dusk = 0; // 0 de día y 1 con alumbrado nocturno.
    bool init(Scene& land);
    void reload(Scene& land);
    void frame(Camera cam, Screen s, const Mesh& m, const Mesh& shadows, const Canvas& ui, float time,
               const Mesh* ghost = nullptr);
};
} // namespace kart
