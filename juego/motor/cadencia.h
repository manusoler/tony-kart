#pragma once
namespace kart {
// Vigila si el dispositivo sostiene el ritmo de dibujo pedido durante la carrera. Si una de
// cada cuatro imágenes llega tarde durante tres tandas seguidas, pide saltar un refresco más:
// un ritmo menor pero regular se ve mejor que alternar imágenes de una y dos pantallas.
struct Cadence {
    static constexpr int window = 90, patience = 3, most = 2;
    int level = 0, frames = 0, late = 0, bad = 0;
    // Intervalo real entre dos imágenes y el esperado, en segundos. Devuelve si cambia el nivel.
    bool feed(double interval, double expected) {
        // Una pausa o una pantalla estática no dicen nada del dispositivo.
        if (expected <= 0 || interval <= 0 || interval > .25)
            return false;
        frames++;
        late += interval > expected * 1.5;
        if (frames < window)
            return false;
        const bool slow = late * 4 > frames;
        frames = late = 0;
        bad = slow ? bad + 1 : 0;
        if (bad < patience || level >= most)
            return false;
        level++;
        bad = 0;
        return true;
    }
};
} // namespace kart
