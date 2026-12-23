#pragma once
#include "juego.h"
#include <atomic>
namespace kart {
// Un productor (hilo gráfico) y un consumidor (AudioTrack). El consumidor nunca accede al juego.
class Mixer {
    static constexpr int slots = 64;
    std::atomic<unsigned> write{0}, read{0};
    std::atomic<unsigned> params{0};
    array<Event, slots> queue{};
    struct Voice {
        float pitch = 0, phase = 0, life = 0, duration = 0, vol = 0, slide = 0, delay = 0;
        int timbre = 0;
    };
    array<Voice, 32> voices{};
    float rpm = 0, motor = 0, stepClock = 0, lastNoise = 0, hiss = 0;
    int beat = 0, tune = -1;
    Random rng;
    void play(float pitch, float volume, float duration, int timbre = 0, float slide = 0, float delay = 0);
    void effect(Sound sound, float power);
    void music(int route);

  public:
    static constexpr int rate = 24000;
    void sync(Game& g);
    void produce(int16_t* samples, int count);
    void silence();
};
} // namespace kart
