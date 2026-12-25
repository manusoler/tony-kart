#include "audio.h"
namespace kart {
void Mixer::sync(Game& g) {
    bool racing = g.page == Page::Running && !g.resumeTime;
    // La pausa, sus ajustes y la cuenta de vuelta callan la música sin cambiar de tema,
    // para que el del circuito siga donde estaba.
    bool held = g.page == Page::Pause || g.page == Page::Retire ||
                (g.page == Page::Options && g.settingsParent == Page::Pause);
    int tune = g.page == Page::Running || held ? g.race.track.id : 8;
    bool paused = held || (g.page == Page::Running && g.resumeTime > 0);
    auto& k = g.race.k[0];
    unsigned speed = unsigned(std::clamp(k.speed * 5, 0.f, 255.f));
    unsigned word = speed | (racing ? 256 : 0) | (racing && k.drift > 0 ? 512 : 0) |
                    (g.profile.music && !paused ? 1024 : 0) | (g.profile.sound ? 2048 : 0) |
                    (racing && k.boost ? 4096 : 0) | (tune << 13);
    // Volver a encender la música es pedir la del juego.
    if (g.profile.music && !wanted && known && guest.exchange(false, std::memory_order_relaxed))
        insisted.store(true, std::memory_order_relaxed);
    wanted = g.profile.music;
    known = true;
    params.store(word, std::memory_order_relaxed);
    unsigned w = write.load(std::memory_order_relaxed);
    for (auto e : g.sounds) {
        if (w - read.load(std::memory_order_acquire) >= slots)
            break;
        queue[w % slots] = e;
        w++;
    }
    write.store(w, std::memory_order_release);
    g.sounds.clear();
}
void Mixer::yield(bool other) {
    if (!other)
        insisted.store(false, std::memory_order_relaxed);
    guest.store(other && !insisted.load(std::memory_order_relaxed), std::memory_order_relaxed);
}
void Mixer::silence() {
    read.store(write.load(std::memory_order_acquire), std::memory_order_release);
    voices = {};
    stepClock = 0;
    beat = 0;
    tune = -1;
    rpm = motor = hiss = 0;
    tail.store(false, std::memory_order_relaxed);
}
void Mixer::play(float pitch, float volume, float duration, int timbre, float slide, float delay) {
    for (auto& v : voices)
        if (v.life <= 0) {
            v = {pitch, 0, duration, duration, volume, slide, delay, timbre};
            return;
        }
}
void Mixer::effect(Sound sound, float power) {
    auto note = [&](float f, float d, float length, float level = .14f, int timbre = 0, float slide = 0) {
        play(f, level * power, length, timbre, slide, d);
    };
    switch (sound) {
        case Sound::Click:
            note(686, 0, .071f, .14f, 1, 152);
            note(1098, .047f, .081f, .094f);
            break;
        case Sound::Ready:
            note(495, 0, .224f, .19f, 1);
            break;
        case Sound::Go:
            note(991, 0, .55f, .192f, 1);
            note(1484, 0, .49f, .077f);
            break;
        case Sound::Pick:
        case Sound::Block:
            note(659, 0, .093f);
            note(987, .064f, .149f);
            note(1319, .123f, .294f, .111f);
            break;
        case Sound::Turbo:
            note(89, 0, .693f, .121f, 2, 565);
            note(2200, 0, .414f, .109f, 3);
            break;
        case Sound::Slide:
            note(660, 0, .277f, .074f, 2, 311);
            break;
        case Sound::Hit:
            note(143, 0, .265f, .204f, 1, -101);
            note(1638, 0, .225f, .162f, 3);
            break;
        case Sound::Jump:
            note(301, 0, .244f, .135f, 1, 411);
            break;
        case Sound::Land:
            note(156, 0, .154f, .128f, 0, -103);
            break;
        case Sound::Fire:
            note(729, 0, .321f, .119f, 2, -561);
            break;
        case Sound::Honk:
            note(333, 0, .362f, .148f, 2);
            note(418, 0, .371f, .13f, 2);
            break;
        case Sound::Magnetic:
            for (int j = 0; j < 4; j++)
                note(495 + 99 * j, j * .078f, .168f, .129f, 1, 155);
            break;
        case Sound::Warn:
            note(1319, 0, .075f, .15f, 1);
            note(1319, .12f, .075f, .15f, 1);
            break;
        case Sound::Lap:
            note(783, 0, .183f);
            note(1174, .144f, .32f);
            break;
        case Sound::Win:
        case Sound::Done: {
            float fanfare[] = {523, 659, 784, 1047, 880, 988, 1175, 1319};
            for (int j = 0; j < (sound == Sound::Win ? 8 : 4); j++) {
                note(fanfare[j], j * .126f, j == 7 ? .712f : .298f, .163f, 1);
                note(fanfare[j] * .5f, j * .126f, .372f, .139f);
            }
            break;
        }
        default:
            break;
    }
}
void Mixer::music(int route) {
    // Frases propias sobre 8 compases. Cambian el ritmo, el motivo y la tonalidad por zona.
    constexpr int motifs[4][16] = {{0, -1, 4, 7, -1, 9, 7, 4, 2, -1, 4, -1, 7, 4, 2, -1},
                                   {0, 3, -1, 7, 10, 7, 5, -1, 3, 5, 7, -1, 3, -1, 2, -1},
                                   {7, 4, 2, -1, 0, 2, 4, 7, -1, 9, 12, -1, 11, 7, 4, -1},
                                   {0, -1, 7, -1, 8, 7, 3, -1, 5, 7, -1, 10, 7, 3, 2, -1}};
    constexpr int key[] = {50, 48, 53, 52, 55, 50, 53, 50, 55};
    constexpr int sequence[] = {0, 5, 7, 0, 0, 5, 7, 0};
    auto freq = [](int n) { return 440.f * exp2f((n - 69) / 12.f); };
    int bar = (beat / 8) % 8, j = beat % 8;
    int root = key[route] + sequence[bar];
    int scale = (route + (bar / 4) * 2) % 4;
    int melody = motifs[scale][(beat + route * 2) % 16];
    if (melody >= 0)
        play(freq(root + 12 + melody), .064f, j % 3 ? .218f : .357f, route % 2 ? 1 : 2);
    if (!(j % 2) || j == 5) {
        play(freq(root - 12 + ((j == 4 || j == 5) ? 7 : 0)), .101f, .274f, 1);
        if (j == 0 || j == 4)
            play(135, .118f, .161f, 0, -98);
    }
    if (j == 3 || j == 6) {
        play(freq(root), .045f, .163f, 1);
        play(freq(root + (scale % 2 ? 3 : 4)), .033f, .172f, 2);
        play(freq(root + 7), .041f, .182f, 1);
    }
    if (j == 2 || j == 6)
        play(400, .058f, .109f, 3);
    if (j % 2)
        play(1400, .029f, .062f, 3);
    beat = (beat + 1) % 64;
    stepClock += 30.f / (route == 8 ? 108.f : 118.f + (route % 4) * 5.5f);
}
void Mixer::produce(int16_t* samples, int count) {
    unsigned word = params.load(std::memory_order_relaxed);
    bool active = word & 256, sliding = word & 512,
         song = (word & 1024) && !guest.load(std::memory_order_relaxed), sfx = word & 2048,
         turbo = word & 4096;
    int route = word >> 13;
    unsigned r = read.load(std::memory_order_relaxed), w = write.load(std::memory_order_acquire);
    while (r != w) {
        auto e = queue[(r++) % slots];
        if (sfx)
            effect(e.sound, e.power);
    }
    read.store(r, std::memory_order_release);
    if (route != tune) {
        tune = route;
        beat = 0;
        stepClock = 0;
    }
    float speed = (word & 255) * .2f;
    float target = active && sfx ? 57 + speed * 3.1f + fmodf(speed, 9) * 4.3f : 0;
    constexpr float tick = 1.f / rate;
    for (int j = 0; j < count; j++) {
        if (song) {
            if (stepClock <= 0)
                music(route);
            stepClock -= tick;
        }
        float noise = rng.range(-1, 1);
        hiss = .9f * hiss + .1f * noise;
        float sample = 0;
        rpm += (target - rpm) * .00099f;
        constexpr float fade = tick / .008f;
        engine = approach(engine, active && sfx, fade);
        rush = approach(rush, turbo, fade);
        skid = approach(skid, sliding, fade);
        if (engine > 0) {
            motor = wrap(motor + TAU * tick * rpm);
            sample = (sinf(motor) * .633f + .33f * sinf(motor * 2 + .17f) +
                      .248f * sinf(motor * 4 + hiss * .12f)) *
                     (.051f + .034f * sat(speed / 29));
            sample += hiss * (.034f + speed * .0013f + rush * .244f);
            sample += skid * (.029f * (noise - lastNoise) + .026f * sinf(6 * motor + hiss * .338f));
            sample *= engine;
        }
        for (auto& v : voices)
            if (v.life > 0) {
                if (v.delay > 0) {
                    v.delay -= tick;
                    continue;
                }
                float t = 1 - v.life / v.duration;
                float wave = sinf(v.phase);
                if (v.timbre == 1)
                    wave += .32f * sinf(v.phase * 2) + .18f * sinf(v.phase * 3);
                else if (v.timbre == 2)
                    wave = .82f * wave + .34f * sinf(v.phase * 3) + .19f * sinf(v.phase * 5);
                else if (v.timbre == 3)
                    wave = .74f * (noise - lastNoise) + .26f * noise;
                float env = sq(1 - t) * sat((v.duration - v.life) * 284.f);
                v.phase = wrap(v.phase + TAU * tick * (v.pitch + v.slide * t));
                v.life -= tick;
                sample += wave * v.vol * env;
            }
        lastNoise = noise;
        loud = approach(loud, sfx || song, tick / .008f);
        float out = sample * 1.56f * loud;
        samples[j] = int16_t(std::clamp(31200.f * out / (1 + .85f * fabsf(out)), -32767.f, 32767.f));
    }
    bool alive = engine > 0;
    for (const auto& v : voices)
        alive = alive || (v.life > 0 && loud > 0);
    tail.store(alive, std::memory_order_relaxed);
}
} // namespace kart
