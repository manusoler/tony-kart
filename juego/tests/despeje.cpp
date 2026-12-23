#include "escenario.h"
using namespace kart;
int main() {
    int errors = 0;
    for (int id = 0; id < tracks; id++) {
        Track t;
        t.create(id);
        Scene scene;
        city(scene, t);
        int issues = 0;
        for (const auto& part : scene.scenes) {
            int n = 0;
            V3 example{};
            int section = 0;
            float best = 100;
            auto inspect = [&](V3 p) {
                if (p.y < .94f || p.y > 32)
                    return;
                int k = 0;
                float limit = 225;
                for (int j = 0; j < int(t.samples.size()); j += 9) {
                    float a = (p.flat() - t.samples[j].p.flat()).len2();
                    if (a < limit) {
                        limit = a;
                        k = j;
                    }
                }
                if (limit > 221)
                    return;
                float closest = limit;
                int where = k;
                for (int j = k - 6; j <= k + 6; j++) {
                    int mark = (j + int(t.length)) % int(t.length);
                    float r = (p.flat() - t.samples[mark].p.flat()).len2();
                    if (r < closest) {
                        closest = r;
                        where = mark;
                    }
                }
                auto q = t.samples[where];
                float height = p.y - q.p.y - q.grade * dot(p.flat() - q.p.flat(), fwd(q.yaw));
                float d = dot(p.flat() - q.p.flat(), q.right());
                float margin = sqrtf(closest) - t.width(where, d);
                if (margin < -.15f && height > -.008f && height < 3.12f) {
                    n++;
                    if (margin < best) {
                        best = margin;
                        section = where;
                        example = p;
                    }
                }
            };
            auto& m = part.mesh;
            for (auto& v : m.vertices)
                inspect(v.p);
            for (size_t i = 0; i < m.indices.size(); i += 3) {
                auto a = m.vertices[m.indices[i]].p, b = m.vertices[m.indices[i + 1]].p,
                     c = m.vertices[m.indices[i + 2]].p;
                int count =
                    std::min(21, int(std::max({(b - a).len(), (c - b).len(), (a - c).len()}) / 1.94f));
                for (int j = 0; j < count; j++)
                    for (int k = 0; k < count - j; k++)
                        inspect(a + (b - a) * ((j + .25f) / count) + (c - a) * ((k + .25f) / count));
            }
            if (n) {
                printf(
                    "%d | zona %.0f,%.0f R%.0f %d muestras, a %.1f m del borde, xyz:(%.1f,%.1f,%.1f) s%d\n",
                    id, part.center.x, part.center.z, part.extent, n, best, example.x, example.y, example.z,
                    section);
                issues++;
                errors++;
            }
        }
        printf("Circuito %d, %d zonas obstruidas\n", id, issues);
    }
    return errors ? 1 : 0;
}
