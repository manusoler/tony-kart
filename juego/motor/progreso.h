#pragma once
#include "carrera.h"
namespace kart {
struct Outfit {
    int driver = 0, car = 0, finish = 0;
};
struct Cup {
    int next = 0, skill = 1;
    Outfit entrant;
    array<int, pilots> scores{}, first{}, last{};
    array<int, pilots> standings() const;
    void score(const Race& race);
    // Puesto del jugador en la clasificación.
    int place() const;
    bool finished() const { return next == 4; }
    // Empezada y sin terminar: se puede continuar.
    bool running() const { return next > 0 && next < 4; }
};
struct Profile {
    Outfit chosen;
    bool automatic = true, music = true, sound = true, tutorial = true, ghost = true;
    // Un perfil nuevo empieza en Paseo, el nivel que la guía recomienda para aprender.
    int skill = 0, aid = 2, route = 0;
    // Mandos táctiles invertidos para zurdos: las flechas a la derecha y los pedales a la izquierda.
    bool mirror = false;
    // Lo que sonaba antes de silenciar desde la portada, para devolverlo igual.
    bool mutedSound = false, mutedMusic = false;
    uint32_t starts = 0, wins = 0;
    array<Cup, 2> cup{};
    int trophies[2][3]{};
    array<int, tracks> podium{};
    array<Ghost, tracks> best;
    bool unlocked(int finish) const;
    // El perfil completo, o sin las trazadas de los fantasmas cuando van en su propio fichero.
    vector<uint8_t> save(bool replays = true) const;
    bool load(const vector<uint8_t>& bytes);
    // Las trazadas, aparte del perfil: solo se reescriben al batir un récord. Cada una lleva
    // su tiempo y solo se adjunta al récord con el que se grabó.
    vector<uint8_t> ghosts() const;
    bool attach(const vector<uint8_t>& bytes);
};
} // namespace kart
