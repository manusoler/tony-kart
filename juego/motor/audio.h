#pragma once
#include "juego.h"
#include <atomic>
namespace kart {
// Un productor (hilo gráfico) y un consumidor (AudioTrack). El consumidor nunca accede al juego.
class Mixer {
    static constexpr int slots = 64;
    std::atomic<unsigned> write{0}, read{0};
    std::atomic<unsigned> params{0};
    // El jugador ya escuchaba su propia música: la del juego calla hasta que se cambie en Ajustes.
    std::atomic<bool> guest{false};
    // La encendió en Ajustes mientras sonaba la otra: se respeta hasta que la otra termine.
    std::atomic<bool> insisted{false};
    // Aún suena algo: una nota, el motor o el apagado gradual.
    std::atomic<bool> tail{false};
    bool wanted = false, known = false;
    array<Event, slots> queue{};
    struct Voice {
        float pitch = 0, phase = 0, life = 0, duration = 0, vol = 0, slide = 0, delay = 0;
        int timbre = 0;
    };
    array<Voice, 32> voices{};
    // Entrada y salida del motor, el turbo y el derrape: cortarlos en seco chasquea.
    float engine = 0, rush = 0, skid = 0;
    // Volumen general: también baja en unos milisegundos cuando todo queda en silencio.
    float loud = 0;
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
    void yield(bool other);
    // No hay nada que mezclar ahora mismo: ni música, propia y sin pausar, ni motor, ni efectos
    // sonando o en cola.
    bool muted() const {
        const unsigned word = params.load(std::memory_order_relaxed);
        const bool song = (word & 1024) && !guest.load(std::memory_order_relaxed);
        const bool effects = (word & 2048) && ((word & 256) || read.load(std::memory_order_relaxed) !=
                                                                   write.load(std::memory_order_acquire));
        return !song && !effects && !tail.load(std::memory_order_relaxed);
    }
};
} // namespace kart
