#include "audio.h"
#include "cadencia.h"
#include <jni.h>
#include <chrono>
#include <memory>
#include <utility>
namespace {
using namespace kart;
using Clock = std::chrono::steady_clock;
std::unique_ptr<Game> app;
Render renderer;
Mixer mixer;
Clock::time_point last;
// Marcas de vsync de Choreographer en nanosegundos. Cero si la actividad no las envía.
jlong stamp = 0, lastStamp = 0;
// Intervalo entre imágenes que la actividad espera, en nanosegundos, y su vigilante.
jlong budget = 0;
Cadence cadence;
bool ready = false, idle = false;
// Pantallas con movimiento. Las demás solo se redibujan al tocarlas.
bool animated() {
    switch (app->page) {
        case Page::Home:
        case Page::Intro:
        case Page::Running:
        case Page::Finish:
        case Page::Standings:
        case Page::Pick:
        case Page::Garage:
        case Page::Cups:
            return true;
        default:
            return false;
    }
}
// Mantener todo el acceso al estado de partida en el hilo de GLSurfaceView.
jbyteArray pack(JNIEnv* env, const vector<uint8_t>& bytes) {
    auto result = env->NewByteArray(jsize(bytes.size()));
    if (result)
        env->SetByteArrayRegion(result, 0, jsize(bytes.size()), reinterpret_cast<const jbyte*>(bytes.data()));
    return result;
}
vector<uint8_t> unpack(JNIEnv* env, jbyteArray bytes) {
    vector<uint8_t> data;
    if (bytes && env) {
        auto n = env->GetArrayLength(bytes);
        if (n > 0 && n <= 1300000) {
            data.resize(n);
            env->GetByteArrayRegion(bytes, 0, n, reinterpret_cast<jbyte*>(data.data()));
        }
    }
    return data;
}
// El perfil viaja sin las trazadas de los fantasmas, que tienen su propio fichero.
jbyteArray save(JNIEnv* env) {
    if (!app || !app->dirty || !env)
        return nullptr;
    auto result = pack(env, app->profile.save(false));
    if (result)
        app->dirty = false;
    return result;
}
} // namespace
#define JNI_METHOD(ret, name) extern "C" JNIEXPORT ret JNICALL Java_es_tonykart_almeria_Tony_##name
JNI_METHOD(jboolean, init)(JNIEnv* env, jclass, jbyteArray bytes, jbyteArray replays) {
    if (!app) {
        app.reset(new Game);
        app->init(unpack(env, bytes), unpack(env, replays));
    } else
        app->pause();
    ready = app->initGraphics(renderer);
    last = Clock::now();
    lastStamp = 0;
    idle = false;
    if (ready)
        INFO("Motor listo. Pista %d. Guardado %u", app->land.id, app->profile.starts);
    return ready;
}
JNI_METHOD(void, size)(JNIEnv*, jclass, jint width, jint height, jint l, jint r, jint t, jint b) {
    if (!ready)
        return;
    Screen screen;
    screen.size(width, height, l, r, t, b);
    app->resize(screen);
}
JNI_METHOD(jbyteArray, render)(JNIEnv* env, jclass) {
    if (!ready)
        return nullptr;
    auto now = Clock::now();
    float delta = std::chrono::duration<float>(now - last).count();
    last = now;
    // Entre fotogramas seguidos manda el intervalo de la pantalla, no el instante en que
    // despierta este hilo, que varía de un fotograma a otro.
    if (!idle && lastStamp > 0 && stamp >= lastStamp && stamp - lastStamp < 1000000000) {
        delta = float(double(stamp - lastStamp) * 1e-9);
        // Solo la carrera exige el ritmo completo. Fuera de ella se vuelve al ritmo normal,
        // para que un bache pasajero no dure más que esa carrera.
        if (app->page == Page::Running)
            cadence.feed(delta, double(budget) * 1e-9);
        else if (app->page != Page::Pause)
            cadence = {};
    }
    // Un fotograma tras una pantalla estática trae una marca antigua. No sirve de referencia.
    lastStamp = idle ? 0 : stamp;
    // Tras una pantalla estática el reloj acumula la espera. No debe restarse de la cuenta atrás.
    if (idle)
        delta = std::min(delta, 1.f / 60);
    app->step(delta);
    app->frame(renderer);
    idle = !animated();
    mixer.sync(*app);
    return save(env);
}
JNI_METHOD(jboolean, needsFrame)(JNIEnv*, jclass) {
    return ready && animated();
}
JNI_METHOD(void, clock)(JNIEnv*, jclass, jlong nanos) {
    stamp = nanos;
}
// La actividad dice cada cuánto espera dibujar y recibe cuántos refrescos más debe saltar.
JNI_METHOD(jint, lag)(JNIEnv*, jclass, jlong expected) {
    budget = expected;
    return cadence.level;
}
// La pantalla solo debe mantenerse encendida mientras se corre.
JNI_METHOD(jboolean, awake)(JNIEnv*, jclass) {
    return ready && (app->page == Page::Intro || app->page == Page::Running);
}
JNI_METHOD(void, touch)(JNIEnv*, jclass, jint action, jint id, jfloat x, jfloat y) {
    if (ready)
        app->touch(action, id, x * app->screen.w, y * app->screen.h);
}
JNI_METHOD(void, key)(JNIEnv*, jclass, jint code, jboolean down) {
    if (ready)
        app->key(Key(code), down);
}
JNI_METHOD(jboolean, back)(JNIEnv*, jclass) {
    return !ready || app->back();
}
JNI_METHOD(jbyteArray, paused)(JNIEnv* env, jclass) {
    if (!app)
        return nullptr;
    app->pause();
    // Al perder el foco se olvidan también los dedos: puede que el sistema no avise al levantarlos.
    app->touch(3, 0, 0, 0);
    mixer.sync(*app);
    last = Clock::now();
    lastStamp = 0;
    return save(env);
}
// Verdadero una sola vez si el perfil recibido no se ha podido leer.
JNI_METHOD(jboolean, unreadable)(JNIEnv*, jclass) {
    return app && std::exchange(app->unreadable, false);
}
// Las trazadas pendientes de escribir. La actividad las pide antes de guardar el perfil.
JNI_METHOD(jbyteArray, ghosts)(JNIEnv* env, jclass) {
    if (!app || !app->ghostsDirty || !env)
        return nullptr;
    auto result = pack(env, app->profile.ghosts());
    if (result)
        app->ghostsDirty = false;
    return result;
}
JNI_METHOD(void, pcm)(JNIEnv* env, jclass, jshortArray samples) {
    int16_t block[384];
    int n = std::min(384, int(env->GetArrayLength(samples)));
    mixer.produce(block, n);
    env->SetShortArrayRegion(samples, 0, n, block);
}
// Verdadero si no hay efectos ni música que mezclar.
JNI_METHOD(jboolean, muted)(JNIEnv*, jclass) {
    return mixer.muted();
}
JNI_METHOD(void, quiet)(JNIEnv*, jclass, jint other) {
    // Negativo: no se ha vuelto a mirar si suena otra música y todo sigue igual.
    if (other >= 0)
        mixer.yield(other > 0);
    mixer.silence();
}
// Lo mismo a mitad de una visita: la música que ya sonaba sigue por donde iba.
JNI_METHOD(void, yield)(JNIEnv*, jclass, jboolean other) {
    mixer.yield(other);
}
