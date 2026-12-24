#pragma once
#include "pista.h"
namespace kart {
struct Drive {
    float turn = 0, gas = 0;
    bool brake = false, drift = false, use = false;
};
struct Racer {
    int driver = 0, car = 0, paint = 0;
    float s = 0, d = 0, speed = 0, yaw = 0, wheel = 0, lean = 0, steer = 0, slip = 0;
    float height = 0, up = 0, air = 0, kick = 0;
    float drift = 0, boost = 0, shield = 0, magnet = 0, spin = 0, safe = 0, horn = 0, bump = 0;
    float take = 0, waiting = 0, finish = 0, spray = 0;
    float target = 0, think = 0, dodge = 0;
    // Derrape pulsado, cargue o no, y tiempo perdiendo gas en curva por no girar.
    bool slide = false;
    float idle = 0;
    // Tiempo que queda de empuje al salir de una curva; lo aprovecha la aceleración.
    float exit = 0;
    // Tiempo que falta para que el derrape vuelva a cargar tras un turbo de derrape.
    float cool = 0;
    // Tiempo con la flecha apoyada contra el borde en recta, con el signo del giro.
    float pin = 0;
    // La flecha está pulsada con el giro a ciegas por encima del límite: no mueve el volante.
    bool stuck = false;
    // Lado hacia el que un rival acaba de empujar el kart: ese golpe de muro no es culpa suya.
    float shoved = 0;
    // Tiempo que le queda a la pulsación actual por haber acompañado a una curva, y su lado.
    float anchor = 0;
    int anchored = 0;
    // Cambios de lado recientes de la flecha y último lado pulsado.
    float flutter = 0;
    // La flecha estaba pulsada en el paso anterior.
    bool held = false;
    // Tiempo que sigue en pantalla el aviso de soltar la flecha tras la última pulsación anulada.
    float warn = 0;
    int side = 0;
    int lap = 0;
    Item item = None;
};
enum class Sound : int {
    Click,
    Pick,
    Ready,
    Go,
    Turbo,
    Slide,
    Hit,
    Block,
    Jump,
    Land,
    Fire,
    Honk,
    Magnetic,
    Lap,
    Win,
    Done,
    Warn,
    Count
};
struct Event {
    Sound sound;
    float power;
};
struct Missile {
    float s, d, life;
    int from, to;
};
struct Slick {
    float s, d, life;
    int from;
};
struct GhostFrame {
    float s, d, yaw, h;
};
struct Ghost {
    static constexpr float step = .1f;
    float time = 0;
    int driver = 0, car = 0, paint = 0;
    vector<GhostFrame> data;
    void add(const Racer& r) { data.push_back({r.s, r.d, r.yaw + r.slip, r.height}); }
    // Un récord puede conservar su tiempo sin la trazada, si su fichero se perdió.
    bool ready() const { return time > 0 && !data.empty(); }
    GhostFrame get(float t) const;
};
struct Race {
    Track track;
    Racer k[pilots];
    Mode mode = Mode::Quick;
    int count = pilots, level = 1, aid = 2;
    float timer = 0, start = 0, lapTime = 0, lapMsg = 0, finishTime = 0, alert = 0, flash = 0;
    double elapsed = 0;
    array<float, laps> splits{};
    array<float, 15> cooldown{};
    Random rng;
    vector<Missile> shots;
    vector<Slick> oil;
    vector<Event> sounds;
    Ghost record;
    bool ended = false;
    void init(int id, Mode m, int skill, int assist, int driver, int car, int paint, uint32_t seed = 98761);
    int position(int who = 0) const;
    array<int, pilots> order() const;
    void tick(float dt, Drive input);
    void activate(int i);
    void impact(int i, float power = 1);
    void boost(int i, float duration);
    void sound(Sound s, float p = 1) {
        if (sounds.size() < 40)
            sounds.push_back({s, p});
    }
    void recover();
    Drive bot(int i, float dt);
    Item pick(int rank);
    bool finished() const { return ended; }
    float height(int i) const { return std::max(k[i].height, track.rampHeight(k[i].s, k[i].d)); }

  private:
    void advance(int i, Drive input, float dt);
    void weapons(float dt);
    void separate();
};
} // namespace kart
