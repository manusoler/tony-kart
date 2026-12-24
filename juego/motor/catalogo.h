#pragma once
#include "base.h"
namespace kart {
constexpr int pilots = 8, cars = 6, tracks = 8, laps = 3;
constexpr float introDuration = 3.65f, finishGuard = .75f;
// Con el acelerador manual, una carrera sin entradas se pausa sola pasado este tiempo, para
// que un teléfono olvidado no mantenga la pantalla encendida.
constexpr float idlePause = 75;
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
// Peso de cada punto de las barras del garaje en la simulación.
constexpr float topShare = .22f, turboShare = .05f, gripShare = .05f, gripCorner = .015f;
// La aceleración se nota al salir de cada curva: durante este tiempo, cada punto por encima
// o por debajo de 7 suma o resta esta velocidad.
constexpr float exitTime = 1.5f, exitShare = .7f;
// Con coches parejos el grupo ya no lo estira el más veloz. Los rivales recuperan ese ritmo.
// Curvatura a partir de la cual el derrape empieza a cargar turbo. Al doble carga entero.
// También cuenta la curva que empieza unos metros por delante.
constexpr float driftCurve = .008f, driftAhead = 20;
// Tras un turbo de derrape, el siguiente derrape no carga hasta que el impulso se agota
// y pasa este respiro. Sin él, encadenar derrapes en una curva daba turbo casi continuo.
constexpr float driftRest = .9f;
// Gas que se pierde en curva con ayuda al giro y el volante suelto.
constexpr float idleCut = .300f;
// Alternar las flechas a ciegas tampoco es conducir: cada cambio de lado suma uno, se olvidan
// a este ritmo por segundo y por encima del límite el giro deja de contar.
constexpr float flutterFade = 1.5f, flutterLimit = 3;
// Una flecha apoyada contra el borde en recta deja de contar como giro pasado este tiempo.
constexpr float pinLimit = 1.f;
// El giro a ciegas (en recta o contra la curva) se acumula hasta este margen sobre el límite
// y se olvida a este ritmo por segundo con la flecha suelta: soltar un instante no lo borra.
constexpr float pinHold = .25f, pinFade = .1f;
// Girar hacia una curva que ya se pisa borra giro a ciegas a este ritmo mientras no se haya
// pasado el límite: unos errores sueltos no dejan sin volante a quien después conduce bien.
constexpr float pinMend = .5f;
constexpr float warnTime = .5f;
// Una pulsación que acompaña a una curva sigue contando este tiempo después de ella: quien
// gira tarde o suelta tarde no gira a ciegas.
constexpr float pinGrace = 1.5f;
// La ayuda al giro mira dónde estará el kart dentro de este tiempo para no llegar al muro.
constexpr float edgeLead = .30f;
// Corrección lateral máxima por paso al separar dos karts: unos 5 m/s.
constexpr float pushStep = .045f;
constexpr float rivalPace[3] = {.135f, .080f, .075f};
// Ritmo extra de los rivales de Paseo en cada circuito. Donde hay más recta, el recorte
// por no girar pesa menos y se ganaba a menudo usando solo los objetos.
constexpr float easyPace[8] = {.012f, .032f, .020f, .028f, .027f, .009f, .035f, .050f};
// Ritmo extra de los rivales de Sport y de Experto en cada circuito, para que la misma
// habilidad rinda parecido en los ocho.
constexpr float hardPace[2][8] = {{.024f, .033f, 0, .008f, .045f, .024f, .002f, .054f},
                                  {0, .055f, -.014f, -.010f, .042f, .034f, .012f, .055f}};
constexpr const char* finishes[] = {"Original", "Coral", "Turquesa", "Lima",
                                    "Noche",    "Perla", "Oro",      "Aurora"};
constexpr Color paints[] = {0, 0xff6f61, 0x00c5d6, 0xaceb21, 0x392469, 0xfffceb, 0xffc124, 0xeb4cde};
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
// Balizas de orientación. El letrero físico y la cámara comparten la misma referencia.
struct Place {
    float s, side;
    const char* name;
};
constexpr Place places[tracks][4] = {
    {{47, 1, "Paseo marítimo"},
     {111, -1, "Maestro Padilla"},
     {243, 1, "Nueva Almería"},
     {912, 1, "El Zapillo"}},
    {{34, 1, "Cable Inglés"}, {207, 1, "Almadrabillas"}, {510, -1, "Estación"}, {918, -1, "Las vías"}},
    {{51, -1, "Dársena"}, {154, 1, "Faro de Poniente"}, {703, 1, "San Telmo"}, {1020, 1, "El Puerto"}},
    {{52, 1, "Feria de Almería"}, {118, -1, "La noria"}, {352, -1, "Estadio"}, {798, 1, "Las casetas"}},
    {{85, 1, "Puerta Purchena"},
     {474, -1, "Plaza Vieja"},
     {574, 1, "Ayuntamiento"},
     {983, -1, "Paseo de Almería"}},
    {{28, -1, "Catedral"}, {101, -1, "Portocarrero"}, {466, 1, "Almedina"}, {692, 1, "La Alcazaba"}},
    {{70, -1, "San Roque"}, {380, 1, "La Chanca"}, {574, 1, "Las cuevas"}, {1067, 1, "Pescadería"}},
    {{50, -1, "Alcazaba"}, {234, 1, "La subida"}, {500, -1, "La Hoya"}, {794, 1, "San Cristóbal"}}};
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
