#include "progreso.h"
#include <zlib.h>
namespace kart {
int Cup::place() const {
    auto order = standings();
    return int(std::find(order.begin(), order.end(), entrant.driver) - order.begin()) + 1;
}
array<int, pilots> Cup::standings() const {
    array<int, pilots> ids{};
    for (int i = 0; i < pilots; i++)
        ids[i] = i;
    std::sort(ids.begin(), ids.end(), [&](int a, int b) {
        if (scores[a] != scores[b])
            return scores[a] > scores[b];
        if (first[a] != first[b])
            return first[a] > first[b];
        return last[a] < last[b];
    });
    return ids;
}
void Cup::score(const Race& r) {
    auto order = r.order();
    for (int i = 0; i < pilots; i++) {
        int id = r.k[order[i]].driver;
        scores[id] += points[i];
        last[id] = i + 1;
        if (!i)
            first[id]++;
    }
    next++;
}
bool Profile::unlocked(int finish) const {
    if (finish < 4)
        return finish >= 0;
    if (finish == 4)
        return wins > 0;
    if (finish == 5) {
        for (auto& b : best)
            if (b.time > 0)
                return true;
        return false;
    }
    if (finish == 6) {
        for (auto& c : trophies)
            for (int med : c)
                if (med == 1)
                    return true;
        return false;
    }
    if (finish == 7) {
        for (auto& c : trophies)
            if (!c[0] && !c[1] && !c[2])
                return false;
        return true;
    }
    return false;
}
// Campos explícitos en little endian. Un perfil truncado o de otra versión se rechaza íntegro.
namespace {
struct Writer {
    vector<uint8_t> out;
    void n(uint32_t x, int len = 1) {
        while (len--) {
            out.push_back(uint8_t(x));
            x >>= 8;
        }
    }
    void kart(Outfit a) {
        n(a.driver);
        n(a.car);
        n(a.finish);
    }
};
struct Reader {
    const vector<uint8_t>& data;
    size_t off = 0;
    bool valid = true;
    unsigned n(unsigned max = 255, int len = 1) {
        if (off + len > data.size()) {
            valid = false;
            return 0;
        }
        unsigned x = 0;
        for (int i = 0; i < len; i++)
            x |= unsigned(data[off++]) << (8 * i);
        if (x > max) {
            valid = false;
            return 0;
        }
        return x;
    }
    Outfit kart() { return {int(n(7)), int(n(5)), int(n(7))}; }
};
constexpr uint32_t profileTag = 0x01414b54, ghostTag = 0x47414b54;
uint32_t millis(float time) {
    return uint32_t(time * 1000 + .5f);
}
void trace(Writer& w, const vector<GhostFrame>& data) {
    w.n(data.size(), 2);
    for (auto f : data) {
        w.n(unsigned(std::max(0.f, f.s) * 100 + .5f), 3);
        w.n(unsigned((f.d + 20) * 100 + .5f), 2);
        w.n(unsigned((f.yaw + 2) * 1000 + .5f), 2);
        w.n(unsigned(f.h * 30 + .5f));
    }
}
// Una trazada es opcional, pero si viene debe durar lo que su tiempo y avanzar siempre.
bool trace(Reader& r, float time, vector<GhostFrame>& data) {
    auto n = r.n(18002, 2);
    if (!r.valid || r.off + n * 8 > r.data.size() ||
        (n && (time == 0 || fabsf(float(n) - time / Ghost::step) > 4)))
        return false;
    data.reserve(n);
    for (unsigned j = 0; j < n; j++) {
        float s = r.n(400000, 3) * .01f, d = r.n(4000, 2) * .01f - 20;
        float yaw = r.n(4000, 2) * .001f - 2, h = r.n() / 30.f;
        if (!r.valid || (!data.empty() && s < data.back().s))
            return false;
        data.push_back({s, d, yaw, h});
    }
    return true;
}
} // namespace
vector<uint8_t> Profile::save(bool replays) const {
    Writer w;
    w.n(profileTag, 4);
    w.kart(chosen);
    // Con todo en silencio, lo que sonaba antes viaja en el segundo bit de cada octeto: el
    // formato no cambia de tamaño y los perfiles anteriores se leen igual.
    const bool silent = !music && !sound;
    w.n(automatic);
    w.n(music + 2 * (silent && mutedMusic));
    w.n(sound + 2 * (silent && mutedSound));
    w.n(tutorial);
    w.n(ghost);
    w.n(skill);
    // Los mandos invertidos viajan en el octeto de la ayuda: el formato no cambia de tamaño.
    w.n(aid + 3 * mirror);
    w.n(route);
    w.n(starts, 4);
    w.n(wins, 4);
    for (auto& c : cup) {
        // Una copa terminada queda reflejada en el palmarés.
        w.n(c.next >= 4 ? 0 : c.next);
        w.n(c.skill);
        w.kart(c.entrant);
        for (int j = 0; j < pilots; j++) {
            w.n(c.scores[j]);
            w.n(c.first[j]);
            w.n(c.last[j]);
        }
    }
    for (auto& c : trophies)
        for (int medal : c)
            w.n(medal);
    for (int p : podium)
        w.n(p);
    for (auto& g : best) {
        w.n(millis(g.time), 4);
        w.kart({g.driver, g.car, g.paint});
        trace(w, replays ? g.data : vector<GhostFrame>{});
    }
    w.n(crc32(0, w.out.data(), w.out.size()), 4);
    return std::move(w.out);
}
vector<uint8_t> Profile::ghosts() const {
    Writer w;
    w.n(ghostTag, 4);
    for (auto& g : best) {
        w.n(millis(g.time), 4);
        trace(w, g.data);
    }
    w.n(crc32(0, w.out.data(), w.out.size()), 4);
    return std::move(w.out);
}
// Un fichero de trazadas dañado se descarta entero. Los tiempos del perfil no dependen de él.
bool Profile::attach(const vector<uint8_t>& bytes) {
    if (bytes.size() < 16 || bytes.size() > 1300000)
        return false;
    Reader r{bytes};
    if (r.n(~0u, 4) != ghostTag)
        return false;
    array<vector<GhostFrame>, tracks> runs;
    array<uint32_t, tracks> times{};
    for (int j = 0; j < tracks; j++) {
        times[j] = r.n(1800000, 4);
        if (!r.valid || !trace(r, times[j] * .001f, runs[j]))
            return false;
    }
    if (!r.valid || r.off + 4 != bytes.size() || r.n(~0u, 4) != crc32(0, bytes.data(), bytes.size() - 4))
        return false;
    for (int j = 0; j < tracks; j++)
        if (best[j].time > 0 && best[j].data.empty() && !runs[j].empty() && millis(best[j].time) == times[j])
            best[j].data = std::move(runs[j]);
    return true;
}
bool Profile::load(const vector<uint8_t>& bytes) {
    if (bytes.size() < 16 || bytes.size() > 1300000)
        return false;
    Reader r{bytes};
    if (r.n(~0u, 4) != profileTag)
        return false;
    Profile p;
    p.chosen = r.kart();
    p.automatic = r.n(1);
    const unsigned music = r.n(2), sound = r.n(2);
    p.music = music == 1;
    p.sound = sound == 1;
    p.mutedMusic = music == 2;
    p.mutedSound = sound == 2;
    p.tutorial = r.n(1);
    p.ghost = r.n(1);
    p.skill = r.n(2);
    // Un guardado anterior trae de 0 a 2: mandos normales.
    const unsigned help = r.n(5);
    p.aid = help % 3;
    p.mirror = help >= 3;
    p.route = r.n(7);
    p.starts = r.n(~0u, 4);
    p.wins = r.n(~0u, 4);
    for (auto& c : p.cup) {
        c.next = r.n(3);
        c.skill = r.n(2);
        c.entrant = r.kart();
        for (int j = 0; j < pilots; j++) {
            c.scores[j] = r.n(60);
            c.first[j] = r.n(4);
            c.last[j] = r.n(8);
        }
    }
    for (auto& c : p.trophies)
        for (int& medal : c)
            medal = r.n(3);
    for (int& pos : p.podium)
        pos = r.n(8);
    for (auto& g : p.best) {
        g.time = r.n(1800000, 4) * .001f;
        auto a = r.kart();
        g.driver = a.driver;
        g.car = a.car;
        g.paint = a.finish;
        if (!r.valid || !trace(r, g.time, g.data))
            return false;
    }
    if (!r.valid || r.off + 4 != bytes.size() || r.n(~0u, 4) != crc32(0, bytes.data(), bytes.size() - 4))
        return false;
    if (!p.unlocked(p.chosen.finish))
        p.chosen.finish = 0;
    *this = std::move(p);
    return true;
}
} // namespace kart
