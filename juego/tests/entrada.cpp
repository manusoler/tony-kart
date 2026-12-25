// Ejecuta las funciones JNI de la aplicación con arreglos de prueba y contextos Mesa reales.
#include "egl.h"
#include "mando.h"
#include "../motor/android.cpp"
#include <thread>

using namespace prueba;
namespace {
// El perfil y las trazadas de los fantasmas, como los dos ficheros de preferencias.
vector<uint8_t> disk, tape;
vector<uint8_t>* fresh = &disk;
array<jshort, 384> block{};
_jbyteArray bytes, replays;
_jshortArray wave;
vector<uint8_t>& store(jarray a) {
    assert(a == &bytes || a == &replays);
    return a == &bytes ? disk : tape;
}
jsize JNICALL length(JNIEnv*, jarray a) {
    return a == &wave ? jsize(block.size()) : jsize(store(a).size());
}
jbyteArray JNICALL allocBytes(JNIEnv*, jsize n) {
    fresh->resize(n);
    return fresh == &disk ? &bytes : &replays;
}
void JNICALL setBytes(JNIEnv*, jbyteArray a, jsize offset, jsize n, const jbyte* buf) {
    assert(offset >= 0 && offset + n <= jsize(store(a).size()));
    std::copy(buf, buf + n, store(a).begin() + offset);
}
void JNICALL readBytes(JNIEnv*, jbyteArray a, jsize offset, jsize n, jbyte* buf) {
    assert(offset >= 0 && offset + n <= jsize(store(a).size()));
    std::copy(store(a).begin() + offset, store(a).begin() + offset + n, buf);
}
void JNICALL setShorts(JNIEnv*, jshortArray a, jsize offset, jsize n, const jshort* buf) {
    assert(a == &wave && offset >= 0 && offset + n <= jsize(block.size()));
    std::copy(buf, buf + n, block.begin() + offset);
}

#define TK(call) Java_es_tonykart_almeria_Tony_##call

void press(Act a, int arg = 0) {
    auto p = center(*app, a, arg);
    for (int state : {0, 1})
        TK(touch)(nullptr, nullptr, state, 6, p.x / app->screen.w, p.z / app->screen.h);
}
void readDisplay(DisplayTest& d) {
    auto pixels = d.pixels();
    int bright = 0, dark = 0;
    for (size_t n = 0; n < pixels.size(); n += 4) {
        bright += pixels[n] > 160;
        dark += pixels[n] < 90;
    }
    assert(bright > 550 && dark > 550);
}
} // namespace
int main() {
    JNINativeInterface_ api{};
    api.NewByteArray = allocBytes;
    api.GetArrayLength = length;
    api.GetByteArrayRegion = readBytes;
    api.SetByteArrayRegion = setBytes;
    api.SetShortArrayRegion = setShorts;
    JNIEnv env{&api};
    {
        DisplayTest d(1024, 512, 0);
        assert(TK(init)(&env, nullptr, nullptr, nullptr));
        TK(size)(&env, nullptr, 1024, 512, 46, 2, 0, 9);
        d.bind();
        assert(!TK(render)(&env, nullptr));
        readDisplay(d);
        assert(TK(needsFrame)(&env, nullptr));
        press(Act::Garage);
        press(Act::Choose, 7);
        press(Act::Model, 3);
        press(Act::Back);
        assert(TK(render)(&env, nullptr));
        Profile p;
        assert(p.load(disk) && p.chosen.driver == 7 && p.chosen.car == 3);
        // Una pantalla estática breve no deja una marca de vsync antigua como referencia.
        TK(clock)(&env, nullptr, jlong(1000000000LL));
        TK(render)(&env, nullptr);
        press(Act::Play);
        TK(render)(&env, nullptr);
        assert(!TK(needsFrame)(&env, nullptr));
        press(Act::PickMode, 0);
        TK(render)(&env, nullptr);
        TK(clock)(&env, nullptr, jlong(1600000000LL));
        const float before = app->since;
        TK(render)(&env, nullptr);
        assert(app->since - before < .05f);
        TK(clock)(&env, nullptr, 0);
        press(Act::Track, 3);
        TK(render)(&env, nullptr);
        readDisplay(d);
        press(Act::Start);
        press(Act::Skip);
        TK(render)(&env, nullptr);
        readDisplay(d);
        press(Act::Grid);
        assert(app->page == Page::Running);
        TK(render)(&env, nullptr);
        waitFor(*app, 6);
        // Las teclas del teclado o del mando conducen igual que los dedos.
        TK(key)(&env, nullptr, jint(Key::Right), true);
        TK(key)(&env, nullptr, jint(Key::Drift), true);
        assert(app->control().turn > 0 && app->control().drift);
        TK(key)(&env, nullptr, jint(Key::Right), false);
        TK(key)(&env, nullptr, jint(Key::Drift), false);
        TK(key)(&env, nullptr, 99, true);
        assert(!app->control().turn && !app->control().drift && app->page == Page::Running);
        // Con marcas de vsync, el tiempo de juego sigue a la pantalla y no al reloj del hilo.
        assert(TK(awake)(&env, nullptr));
        float t0 = 0;
        for (int f = 0; f <= 30; f++) {
            TK(clock)(&env, nullptr, jlong(5000000000LL + f * 16666667LL));
            if (f == 20)
                std::this_thread::sleep_for(std::chrono::milliseconds(60));
            TK(render)(&env, nullptr);
            if (!f)
                t0 = app->race.timer;
        }
        assert(fabsf(app->race.timer - t0 - .5f) < .02f);
        // A su hora no se pide saltar refrescos; con todas las imágenes tarde, sí.
        assert(TK(lag)(&env, nullptr, jlong(16666667)) == 0);
        for (int f = 0; f < int(Cadence::window * Cadence::patience * 30) + 4; f++)
            cadence.feed(1 / 30., double(budget) * 1e-9);
        assert(TK(lag)(&env, nullptr, jlong(33333333)) == 1);
        // Al salir de la carrera se vuelve al ritmo normal: un bache no dura más que esa carrera.
        const Page racing = app->page;
        app->page = Page::Home;
        for (int f = 31; f <= 32; f++) {
            TK(clock)(&env, nullptr, jlong(5000000000LL + f * 16666667LL));
            TK(render)(&env, nullptr);
        }
        assert(TK(lag)(&env, nullptr, jlong(16666667)) == 0);
        app->page = racing;
        TK(clock)(&env, nullptr, 0);
        TK(render)(&env, nullptr);
        TK(pcm)(&env, nullptr, &wave);
        assert(std::any_of(block.begin(), block.end(), [](int v) { return abs(v) > 15; }));
        auto b = center(*app, Act::Right);
        TK(touch)(&env, nullptr, 0, 5, b.x / app->screen.w, b.z / app->screen.h);
        assert(app->held(Act::Right));
    }
    const float timer = app->race.timer;
    {
        // El proceso sobrevive a la destrucción del contexto EGL.
        DisplayTest d(800, 600, 4);
        assert(TK(init)(&env, nullptr, &bytes, nullptr));
        assert(app->page == Page::Pause && !app->control().turn && app->race.timer == timer);
        TK(size)(&env, nullptr, 800, 600, 0, 0, 0, 0);
        d.bind();
        TK(render)(&env, nullptr);
        readDisplay(d);
        assert(!TK(needsFrame)(&env, nullptr) && !TK(awake)(&env, nullptr));
        assert(!TK(back)(&env, nullptr));
        assert(TK(needsFrame)(&env, nullptr));
        // La espera en la pausa no acorta la cuenta de reanudación.
        std::this_thread::sleep_for(std::chrono::milliseconds(300));
        TK(render)(&env, nullptr);
        assert(app->page == Page::Running && app->resumeTime > 1.5f && app->race.timer == timer);
        assert(!TK(paused)(&env, nullptr));
        press(Act::Options);
        press(Act::Music);
        // Un récord nuevo viaja en dos partes: el perfil sin trazadas y el fichero de fantasmas.
        assert(!TK(ghosts)(&env, nullptr));
        auto& run = app->profile.best[2];
        run.time = 100;
        run.driver = 4;
        for (int n = 0; n <= 1000; n++)
            run.data.push_back({n * 3.f, 0, 0, 0});
        app->ghostsDirty = true;
        fresh = &tape;
        assert(TK(ghosts)(&env, nullptr) == &replays && !TK(ghosts)(&env, nullptr));
        fresh = &disk;
        assert(TK(paused)(&env, nullptr) == &bytes);
        assert(disk.size() < 400 && tape.size() > 8000);
        // Callado es no tener nada que mezclar ahora. En pausa la música no cuenta, y los
        // efectos encendidos solo cuentan si hay alguno en cola o sonando.
        app->sounds.clear();
        for (Page page : {Page::Pause, Page::Home})
            for (int mask = 0; mask < 4; mask++)
                for (bool click : {false, true}) {
                    TK(quiet)(&env, nullptr, 0);
                    app->page = page;
                    app->profile.music = mask & 1;
                    app->profile.sound = mask & 2;
                    if (click)
                        app->effect(Sound::Click);
                    mixer.sync(*app);
                    const bool song = page == Page::Home && (mask & 1), effect = click && (mask & 2);
                    assert(TK(muted)(&env, nullptr) == (!song && !effect));
                }
        // La música cedida a otra aplicación tampoco cuenta.
        app->profile.music = true;
        mixer.sync(*app);
        TK(quiet)(&env, nullptr, 0);
        TK(quiet)(&env, nullptr, 1);
        assert(TK(muted)(&env, nullptr));
        TK(quiet)(&env, nullptr, 0);
        assert(!TK(muted)(&env, nullptr));
        TK(quiet)(&env, nullptr, -1);
        app.reset();
    }
    {
        // Sin el fichero de fantasmas el perfil conserva la marca, pero no hay trazada.
        DisplayTest d(854, 480, 0);
        assert(TK(init)(&env, nullptr, &bytes, nullptr));
        assert(fabsf(app->profile.best[2].time - 100) < .01f && !app->profile.best[2].ready());
        app.reset();
    }
    {
        // Al reiniciar el proceso, el perfil se reconstruye únicamente a partir de los bytes de Java.
        DisplayTest d(854, 480, 0);
        assert(TK(init)(&env, nullptr, &bytes, &replays));
        TK(size)(&env, nullptr, 854, 480, 0, 0, 0, 0);
        assert(app->profile.best[2].ready() && app->profile.best[2].data.size() == 1001);
        assert(!TK(ghosts)(&env, nullptr));
        assert(app->page == Page::Home && app->profile.starts == 1 && app->profile.route == 3);
        assert(!app->profile.music && !app->profile.tutorial && app->profile.chosen.driver == 7);
        d.bind();
        assert(!TK(render)(&env, nullptr));
        readDisplay(d);
        assert(TK(back)(&env, nullptr));
        assert(!TK(unreadable)(&env, nullptr));
        app.reset();
    }
    {
        // Un guardado ilegible se avisa una sola vez, para que la actividad aparte la copia.
        DisplayTest d(854, 480, 0);
        disk[disk.size() / 2] ^= 0x5a;
        fresh = &disk;
        assert(TK(init)(&env, nullptr, &bytes, nullptr));
        assert(app->profile.starts == 0);
        assert(TK(unreadable)(&env, nullptr) && !TK(unreadable)(&env, nullptr));
        app.reset();
        assert(TK(init)(&env, nullptr, nullptr, nullptr) && !TK(unreadable)(&env, nullptr));
    }
    puts("JNI, audio, entradas normalizadas, pausa, contexto nuevo, reinicio y guardado correctos.");
}
