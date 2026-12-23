#include "audio.h"
#include <jni.h>
#include <chrono>
#include <memory>
namespace {
using namespace kart;
using Clock = std::chrono::steady_clock;
std::unique_ptr<Game> app;
Render renderer;
Mixer mixer;
Clock::time_point last;
bool ready = false;
// Mantener todo el acceso al estado de partida en el hilo de GLSurfaceView.
jbyteArray save(JNIEnv* env) {
    if (!app || !app->dirty || !env)
        return nullptr;
    auto bytes = app->profile.save();
    auto result = env->NewByteArray(jsize(bytes.size()));
    if (!result)
        return nullptr;
    env->SetByteArrayRegion(result, 0, jsize(bytes.size()), reinterpret_cast<const jbyte*>(bytes.data()));
    app->dirty = false;
    return result;
}
} // namespace
#define JNI_METHOD(ret, name) extern "C" JNIEXPORT ret JNICALL Java_es_tonykart_almeria_Tony_##name
JNI_METHOD(jboolean, init)(JNIEnv* env, jclass, jbyteArray bytes) {
    if (!app) {
        vector<uint8_t> data;
        if (bytes && env) {
            auto n = env->GetArrayLength(bytes);
            if (n > 0 && n <= 1300000) {
                data.resize(n);
                env->GetByteArrayRegion(bytes, 0, n, reinterpret_cast<jbyte*>(data.data()));
            }
        }
        app.reset(new Game);
        app->init(data);
    } else
        app->pause();
    ready = app->initGraphics(renderer);
    last = Clock::now();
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
    app->step(delta);
    app->frame(renderer);
    mixer.sync(*app);
    return save(env);
}
JNI_METHOD(jboolean, needsFrame)(JNIEnv*, jclass) {
    if (!ready)
        return false;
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
JNI_METHOD(void, touch)(JNIEnv*, jclass, jint action, jint id, jfloat x, jfloat y) {
    if (ready)
        app->touch(action, id, x * app->screen.w, y * app->screen.h);
}
JNI_METHOD(jboolean, back)(JNIEnv*, jclass) {
    return !ready || app->back();
}
JNI_METHOD(jbyteArray, paused)(JNIEnv* env, jclass) {
    if (!app)
        return nullptr;
    app->pause();
    mixer.sync(*app);
    last = Clock::now();
    return save(env);
}
JNI_METHOD(void, pcm)(JNIEnv* env, jclass, jshortArray samples) {
    int16_t block[384];
    int n = std::min(384, int(env->GetArrayLength(samples)));
    mixer.produce(block, n);
    env->SetShortArrayRegion(samples, 0, n, block);
}
JNI_METHOD(void, quiet)(JNIEnv*, jclass) {
    mixer.silence();
}
