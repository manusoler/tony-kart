#include "mando.h"
#include <cstddef>
#include <cstdlib>
#include <new>

// Este ejecutable cuenta las reservas ordinarias de C++ durante un ciclo completo del motor.
// No crea una superficie EGL. El controlador de vídeo y la máquina virtual quedan fuera del recuento.
namespace {
struct alignas(std::max_align_t) Block {
    std::size_t n;
};
std::size_t live = 0, peak = 0, count = 0;
void* reserve(std::size_t size) {
    if (size > SIZE_MAX - sizeof(Block))
        throw std::bad_alloc();
    auto* entry = static_cast<Block*>(std::malloc(sizeof(Block) + size));
    if (!entry)
        throw std::bad_alloc();
    new (entry) Block{size};
    live += size;
    peak = std::max(peak, live);
    ++count;
    return entry + 1;
}
void release(void* ptr) {
    if (!ptr)
        return;
    auto* entry = static_cast<Block*>(ptr) - 1;
    assert(count > 0 && live >= entry->n);
    live -= entry->n;
    --count;
    std::free(entry);
}
} // namespace
void* operator new(std::size_t n) {
    return reserve(n);
}
void* operator new[](std::size_t n) {
    return reserve(n);
}
void operator delete(void* p) noexcept {
    release(p);
}
void operator delete[](void* p) noexcept {
    release(p);
}
void operator delete(void* p, std::size_t) noexcept {
    release(p);
}
void operator delete[](void* p, std::size_t) noexcept {
    release(p);
}

using namespace prueba;
namespace {
std::size_t inspect(const Mesh& mesh) {
    assert(mesh.indices.size() % 3 == 0);
    for (auto index : mesh.indices)
        assert(index < mesh.vertices.size());
    for (const auto& v : mesh.vertices)
        assert(std::isfinite(v.p.x) && std::isfinite(v.p.y) && std::isfinite(v.p.z));
    for (const auto& c : mesh.covers)
        assert(c.first >= 0 && c.count >= 0 && std::size_t(c.first + c.count) <= mesh.indices.size());
    return mesh.vertices.size() * sizeof(Vert) + mesh.indices.size() * sizeof(uint32_t);
}
void maxProfile() {
    Profile full;
    for (int id = 0; id < tracks; id++) {
        auto& run = full.best[id];
        run.time = 1800;
        run.driver = id;
        for (int n = 0; n < 18002; n++) {
            float s = routes[id].length * laps * std::min(n, 18000) / 18000.f;
            run.data.push_back({s, 0, 0, 0});
        }
    }
    auto bytes = full.save();
    // Límites en motor/android.cpp y en Tony.java después de codificar en Base64.
    assert(bytes.size() <= 1300000 && 4 * ((bytes.size() + 2) / 3) <= 1800000);
    Profile restored;
    assert(restored.load(bytes) && restored.save() == bytes);
    // El fichero de trazadas cabe en los mismos límites y, con el perfil, lo reconstruye todo.
    const auto runs = full.ghosts();
    assert(runs.size() <= 1300000 && 4 * ((runs.size() + 2) / 3) <= 1800000);
    Profile split;
    assert(split.load(full.save(false)) && split.attach(runs) && split.save() == bytes);
    printf("Los ocho fantasmas de 30 minutos ocupan %zu bytes en el perfil binario.\n", bytes.size());
}
std::size_t cycle() {
    Game g;
    g.init();
    g.profile.tutorial = false;
    std::size_t maximum = 0;
    for (int id = 0; id < tracks; id++) {
        tap(g, Act::Garage);
        tap(g, Act::Choose, id);
        tap(g, Act::Model, id % cars);
        tap(g, Act::Back);
        tap(g, Act::Play);
        tap(g, Act::PickMode, int(Mode::Quick));
        tap(g, Act::Track, id);
        tap(g, Act::Start);
        g.land.create(g.race.track);
        std::size_t size = 0;
        for (auto& part : g.land.scenes) {
            size += inspect(part.mesh);
            part.mesh.free();
            assert(!part.mesh.indices.capacity() && !part.mesh.vertices.capacity());
        }
        maximum = std::max(maximum, size);
        g.draw();
        tap(g, Act::Grid);
        for (float distance : {0.f, 95.f, 335.f, 785.f}) {
            runTo(g, distance);
            g.draw();
            assert(inspect(g.mobile) > 0 && inspect(g.shadows) > 0 && !g.ui.points.empty());
        }
        g.pause();
        tap(g, Act::Retire);
        tap(g, Act::Confirm);
        // La salida lleva a los circuitos: dos pasos atrás hasta la portada.
        tap(g, Act::Back);
        tap(g, Act::Back);
        assert(g.page == Page::Home);
    }
    return maximum;
}
} // namespace

int main() {
    auto before = live, blocks = count;
    maxProfile();
    auto maxTrack = cycle();
    for (int i = 1; i < 5; i++) {
        assert(live == before && count == blocks);
        assert(cycle() == maxTrack);
    }
    assert(live == before && count == blocks);
    printf(
        "40 cargas de circuito. Malla estática máxima %.1f MiB, pico de reservas ordinarias de C++ %.1f MiB, "
        "sin reservas pendientes al salir.\n",
        maxTrack / 1048576., (peak - before) / 1048576.);
}
