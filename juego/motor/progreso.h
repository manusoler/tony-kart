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
};
struct Profile {
    Outfit chosen;
    bool automatic = true, music = true, sound = true, tutorial = true, ghost = true;
    int skill = 1, aid = 2, route = 0;
    uint32_t starts = 0, wins = 0;
    array<Cup, 2> cup{};
    int trophies[2][3]{};
    array<int, tracks> podium{};
    array<Ghost, tracks> best;
    bool unlocked(int finish) const;
    vector<uint8_t> save() const;
    bool load(const vector<uint8_t>& bytes);
};
} // namespace kart
