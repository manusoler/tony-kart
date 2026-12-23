#pragma once
#include "base.h"
namespace kart {
constexpr int pilots = 8, cars = 6, tracks = 8, laps = 3;
struct Driver {
    const char* name;
    Color suit, trim;
};
constexpr Driver drivers[pilots] = {{"Tony", 0xf23632, 0xffd130}, {"Bruno", 0x1764f5, 0x55ffe5},
                                    {"Vega", 0xb950ee, 0xffbd36}, {"Manu", 0xff861a, 0x136a91},
                                    {"Camu", 0x56c644, 0xffdb40}, {"Gavi", 0x38caff, 0xf9554c},
                                    {"Pita", 0x139e92, 0xffca26}, {"Indalín", 0xe87931, 0x44f9ff}};
struct Vehicle {
    const char* name;
    float top, acc, grip;
    Color color;
};
constexpr Vehicle vehicles[cars] = {{"Clásico", 7, 7, 7, 0xf43136},  {"Buggy", 6, 9, 6, 0xffad15},
                                    {"Fórmula", 10, 5, 6, 0x1d7cff}, {"Todoterreno", 5, 7, 9, 0x0fb97f},
                                    {"Retro", 9, 7, 5, 0xcf49c6},    {"Lancha", 7, 5, 9, 0x18b9dd}};
constexpr const char* finishes[] = {"Original", "Coral", "Turquesa", "Lima",
                                    "Noche",    "Perla", "Oro",      "Aurora"};
constexpr Color paints[] = {0, 0xf83845, 0x00c5d6, 0xaceb21, 0x392469, 0xfffceb, 0xffc124, 0xeb4cde};
inline Color paint(int car, int finish) {
    return finish ? paints[finish] : vehicles[car].color;
}
constexpr const char* cups[] = {"Copa del Mar", "Copa de la Alcazaba"};
constexpr const char* levels[] = {"Paseo", "Sport", "Experto"};
constexpr const char* assists[] = {"Sin ayuda", "Suave", "Alta"};
constexpr const char* modes[] = {"Carrera rápida", "Campeonato", "Contrarreloj"};
enum class Mode : int { Quick, Cup, Clock };
enum Item : int { None, Boost, Shield, Tomato, Oil, Horn, Magnet };
constexpr const char* itemNames[] = {"Sin objeto", "Turbo de levante", "Escudo solar", "Tomate",
                                     "Aceite",     "Bocina",           "Imán"};
constexpr Color itemColors[] = {0x334a6a, 0xff9021, 0x0fdbe9, 0xff4b40, 0x9952f8, 0xffdf39, 0xec548e};
constexpr int points[8] = {15, 12, 10, 8, 6, 4, 2, 1};
struct Route {
    const char *name, *zone, *tip;
    Color accent;
    float length, dusk;
};
constexpr Route routes[tracks] = {
    {"El Zapillo", "Paseo marítimo · Nueva Almería", "Abre la curva junto al mar", 0x05c5df, 1020, 0},
    {"Cable Inglés", "Almadrabillas · Estación", "Pasa bajo los arcos de hierro", 0xf57338, 1080, .26f},
    {"Puerto", "San Telmo · Dique de Poniente", "Busca la rampa del faro", 0x148bff, 1120, .55f},
    {"Feria del Andarax", "Recinto ferial · Estadio", "Derrapa bajo las luces de feria", 0xff4da4, 1140, 1},
    {"Puerta Purchena", "Paseo de Almería · Plaza Vieja", "Enlaza los giros de la plaza", 0x905ae8, 1060,
     .15f},
    {"La Catedral", "Almedina · Plaza de la Catedral", "Traza por dentro en el casco antiguo", 0xfaa51f, 1100,
     .38f},
    {"La Chanca", "Pescadería · San Roque", "Aprovecha la bajada al puerto", 0x0fc492, 1150, .08f},
    {"La Alcazaba", "La Hoya · Cerro de San Cristóbal", "Reserva el turbo para la subida", 0xdf6842, 1180,
     .59f}};
inline string number(int n) {
    return std::to_string(n);
}
inline string clockString(float t) {
    if (!(t > 0))
        return "--:--.--";
    int cs = int(std::min(359999.f, t) * 100 + .5f);
    char buf[32];
    snprintf(buf, sizeof(buf), "%d:%02d.%02d", cs / 6000, cs / 100 % 60, cs % 100);
    return buf;
}
} // namespace kart
