// Ejecuta las funciones JNI de la aplicación con arreglos de prueba y contextos Mesa reales.
#include "egl.h"
#include "mando.h"
#include "../motor/android.cpp"

using namespace prueba;
namespace {
vector<uint8_t> disk;
array<jshort, 384> block{};
_jbyteArray bytes;
_jshortArray wave;
jsize JNICALL length(JNIEnv*, jarray a) {
    return a == &bytes ? jsize(disk.size()) : jsize(block.size());
}
jbyteArray JNICALL allocBytes(JNIEnv*, jsize n) {
    disk.resize(n);
    return &bytes;
}
void JNICALL setBytes(JNIEnv*, jbyteArray a, jsize offset, jsize n, const jbyte* buf) {
    assert(a == &bytes && offset >= 0 && offset + n <= jsize(disk.size()));
    std::copy(buf, buf + n, disk.begin() + offset);
}
void JNICALL readBytes(JNIEnv*, jbyteArray a, jsize offset, jsize n, jbyte* buf) {
    assert(a == &bytes && offset >= 0 && offset + n <= jsize(disk.size()));
    std::copy(disk.begin() + offset, disk.begin() + offset + n, buf);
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
        assert(TK(init)(&env, nullptr, nullptr));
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
        press(Act::Play);
        assert(!TK(needsFrame)(&env, nullptr));
        press(Act::PickMode, 0);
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
        assert(TK(init)(&env, nullptr, &bytes));
        assert(app->page == Page::Pause && !app->control().turn && app->race.timer == timer);
        TK(size)(&env, nullptr, 800, 600, 0, 0, 0, 0);
        d.bind();
        TK(render)(&env, nullptr);
        readDisplay(d);
        assert(!TK(needsFrame)(&env, nullptr));
        assert(!TK(back)(&env, nullptr));
        assert(TK(needsFrame)(&env, nullptr));
        assert(!TK(paused)(&env, nullptr));
        press(Act::Options);
        press(Act::Music);
        assert(TK(paused)(&env, nullptr));
        TK(quiet)(&env, nullptr);
        app.reset();
    }
    {
        // Al reiniciar el proceso, el perfil se reconstruye únicamente a partir de los bytes de Java.
        DisplayTest d(854, 480, 0);
        assert(TK(init)(&env, nullptr, &bytes));
        TK(size)(&env, nullptr, 854, 480, 0, 0, 0, 0);
        assert(app->page == Page::Home && app->profile.starts == 1 && app->profile.route == 3);
        assert(!app->profile.music && !app->profile.tutorial && app->profile.chosen.driver == 7);
        d.bind();
        assert(!TK(render)(&env, nullptr));
        readDisplay(d);
        assert(TK(back)(&env, nullptr));
    }
    puts("JNI, audio, entradas normalizadas, pausa, contexto nuevo, reinicio y guardado correctos.");
}
