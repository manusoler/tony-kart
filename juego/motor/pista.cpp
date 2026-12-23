#include "pista.h"
namespace kart {
// Polígonos de control en planta, con la segunda coordenada en metros de altura.
// Cada vuelta arranca frente al este para compartir la orientación del minimapa.
static vector<V3> controls(int index) {
    switch (index) {
        case 0: // Paseo, curvas largas del auditorio y doble S entre bloques.
            return {{0, 1, 118},   {133, 1, 118}, {192, 1, 80},  {183, 2, 24},    {106, 3, 7},
                    {98, 5, -91},  {12, 5, -122}, {-57, 4, -66}, {-125, 4, -105}, {-194, 3, -80},
                    {-196, 2, -1}, {-134, 1, 34}, {-158, 1, 118}};
        case 1: // Recta paralela a la vía, muelle con retorno y horquilla de la estación.
            return {{0, 2, 90},    {76, 2, 90},     {99, 3, 169},   {177, 3, 169},
                    {182, 2, 38},  {96, 2, -4},     {167, 4, -118}, {30, 6, -138},
                    {-26, 3, -45}, {-151, 4, -118}, {-173, 4, 0},   {-102, 2, 90}};
        case 2: // Dársena interior, muelle largo, rampa al castillo y carretera costera.
            return {{0, 1, 112},     {201, 1, 112},  {202, 1, 38},   {21, 1, 34},
                    {-12, 2, -34},   {103, 3, -53},  {116, 4, -128}, {-97, 10, -127},
                    {-185, 18, -65}, {-201, 14, 14}, {-139, 5, 39},  {-102, 1, 112}};
        case 3: // Dos grandes lóbulos, estrechamiento bajo la noria y tramo de casetas.
            return {{0, 2, 84},     {120, 2, 84},  {183, 2, 24},  {185, 3, -71},  {113, 4, -134},
                    {42, 3, -112},  {-7, 2, -21},  {-94, 5, -91}, {-177, 3, -60}, {-181, 2, 32},
                    {-135, 2, 146}, {-59, 2, 145}, {-60, 2, 84}};
        case 4: // Manzanas del centro y rodeo de la plaza porticada.
            return {{0, 3, 130},   {137, 3, 130},  {137, 4, 24},   {36, 4, 26},   {36, 6, -57},
                    {150, 6, -58}, {150, 7, -152}, {-65, 7, -148}, {-55, 5, -47}, {-166, 4, -45},
                    {-162, 3, 66}, {-67, 3, 67},   {-65, 3, 130}};
        case 5: // Plaza de la Catedral, curva del Sol y cuestas de la Almedina.
            return {{0, 3, 116},    {122, 3, 116}, {165, 4, 42},   {75, 6, 0},     {164, 8, -66},
                    {90, 11, -141}, {3, 14, -137}, {-17, 12, -30}, {-97, 12, -30}, {-164, 8, -125},
                    {-197, 6, 36},  {-116, 5, 29}, {-89, 3, 116}};
        case 6: // Cuesta de San Roque, zigzag de las cuevas y bajada a Pescadería.
            return {{0, 2, 123},    {162, 2, 123},   {150, 5, 28},     {48, 9, 20},     {57, 13, -41},
                    {156, 15, -52}, {121, 17, -141}, {-100, 24, -132}, {-173, 19, -64}, {-127, 14, -14},
                    {-37, 10, -36}, {-56, 6, 42},    {-163, 4, 73},    {-135, 2, 123}};
        default: // Las dos laderas de La Hoya, cresta y bajada en eses.
            return {{0, 4, 138},      {118, 4, 138}, {181, 7, 48},   {119, 13, -12}, {167, 20, -133},
                    {50, 25, -148},   {5, 19, -51},  {28, 13, 38},   {-61, 10, 37},  {-79, 17, -80},
                    {-164, 21, -118}, {-199, 15, 8}, {-138, 10, 25}, {-104, 4, 138}};
    }
}
void Track::create(int index) {
    id = std::clamp(index, 0, tracks - 1);
    auto a = controls(id);
    // Subdivisión de Chaikin y remuestreo por distancia recorrida.
    for (int it = 0; it < 6; it++) {
        vector<V3> b;
        for (size_t i = 0; i < a.size(); i++) {
            auto p = a[i], q = a[(i + 1) % a.size()];
            b.push_back(mix(p, q, .25f));
            b.push_back(mix(p, q, .75f));
        }
        a.swap(b);
    }
    const auto origin = controls(id).front();
    auto nearest = std::min_element(a.begin(), a.end(),
                                    [&](V3 p, V3 q) { return (p - origin).len2() < (q - origin).len2(); });
    std::rotate(a.begin(), nearest, a.end());
    a.push_back(a.front());
    vector<float> dist{0};
    for (size_t i = 1; i < a.size(); ++i)
        dist.push_back(dist.back() + (a[i] - a[i - 1]).len());
    length = routes[id].length;
    float scale = length / dist.back();
    const int n = int(length);
    samples.resize(n);
    size_t i = 1;
    lo = {999, 999};
    hi = {-999, -999};
    for (int j = 0; j < n; ++j) {
        float s = j / scale;
        while (i + 1 < a.size() && dist[i] < s)
            ++i;
        auto& p = samples[j].p;
        p = mix(a[i - 1], a[i], (s - dist[i - 1]) / (dist[i] - dist[i - 1]));
        p.x *= scale;
        p.z *= scale;
        lo = {std::min(lo.x, p.x), std::min(lo.z, p.z)};
        hi = {std::max(hi.x, p.x), std::max(hi.z, p.z)};
    }
    auto atI = [&](int j) -> Sample& { return samples[(j + n) % n]; };
    for (int j = 0; j < n; ++j) {
        auto v = atI(j + 2).p - atI(j - 2).p;
        samples[j].yaw = v.flat().dir();
        samples[j].grade = v.y / v.flat().len();
    }
    for (int j = 0; j < n; ++j)
        samples[j].curve = wrap(atI(j + 3).yaw - atI(j - 3).yaw) / 6;
    half = id == 0 ? 7.4f : id == 4 || id == 5 ? 6.55f : 6.95f;
    // Un ramal interior con acceso gradual. Se evita colocarlo en horquillas cerradas.
    static constexpr float targets[] = {.208f, .625f, .66f, .215f, .279f, .745f, .524f, .586f};
    float best = -1;
    for (int k = 100; k < n - 90; k++) {
        if (fabsf(k - targets[id] * n) > .068f * n)
            continue;
        float turn = wrap(atI(k + 35).yaw - atI(k - 35).yaw);
        float tight = 0;
        for (int off = -45; off < 46; off += 2)
            tight = std::max(tight, fabsf(atI(k + off).curve));
        float score = fabsf(turn) - .005f * fabsf(k - targets[id] * n) - std::max(0.f, tight - .041f) * 60;
        if (score > best) {
            best = score;
            shortcut = {float(k), 54, turn > 0 ? 1.f : -1.f};
        }
    }
    // Lugares sin solapes para cada serie. El tercer acelerador premia la vía estrecha.
    vector<float> used{shortcut.center - 23, shortcut.center + 22};
    auto slot = [&](float f) {
        float at = roundf(f * length);
        for (int step = 0; step < 200; step++) {
            float s = at + ((step & 1) ? 1 : -1) * float(step / 2);
            if (s < 46 || s > length - 48)
                continue;
            bool ok = true;
            for (float b : used)
                if (fabsf(b - s) < 44)
                    ok = false;
            if (ok) {
                used.push_back(s);
                return s;
            }
        }
        return at;
    };
    float sign = (id & 1) ? -1 : 1;
    for (int j = 0; j < 5; ++j) {
        float s = slot(.065f + .197f * j);
        for (int k = 0; k < 3; ++k)
            boxes[j * 3 + k] = {s, (k - 1) * 4.1f, 1.58f};
    }
    jumps = {{{slot(.16f + .01f * id), -3.1f * sign, 2.38f},
              {slot(.50f + .006f * id), 3.12f * sign, 2.52f},
              {slot(.82f + .01f * id), 0, 2.42f}}};
    pads = {{{slot(.342f), sign * 3.1f, 2.28f},
             {slot(.738f), -sign * 3.1f, 2.38f},
             {shortcut.center, shortcut.side * (half + 3.46f), 2.52f}}};
}
Sample Track::get(float s) const {
    const float f = local(s);
    const int i = int(f) % int(samples.size());
    const auto& a = samples[i];
    const auto& b = samples[(i + 1) % samples.size()];
    float t = f - floorf(f);
    return {mix(a.p, b.p, t), lerpAngle(a.yaw, b.yaw, t), mix(a.grade, b.grade, t), mix(a.curve, b.curve, t)};
}
float Track::rampHeight(float s, float d) const {
    float l = local(s);
    for (auto r : jumps)
        if (l >= r.s - 6 && l <= r.s && fabsf(d - r.d) < r.half)
            return (l - r.s + 6) * .17f;
    return 0;
}
} // namespace kart
