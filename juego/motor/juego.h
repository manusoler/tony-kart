#pragma once
#include "progreso.h"
#include "vista.h"
namespace kart {
enum class Page {
    Home,
    Modes,
    Pick,
    Cups,
    Garage,
    Options,
    Records,
    Learn,
    Intro,
    Running,
    Pause,
    Finish,
    Standings,
    Retire,
    Replace
};
enum class Act {
    Nil,
    Back,
    Play,
    Garage,
    Options,
    Records,
    Learn,
    PickMode,
    Track,
    Cup,
    Level,
    ResumeCup,
    Start,
    Choose,
    Model,
    Paint,
    Rotate,
    Sound,
    Music,
    Automatic,
    Aid,
    Ghost,
    Mirror,
    Skip,
    Grid,
    Next,
    Pause,
    Resume,
    Reset,
    Recover,
    Retire,
    Menu,
    Confirm,
    Replay,
    NextRound,
    Places,
    Left,
    Right,
    Gas,
    Brake,
    Drift,
    Use,
    Mute,
    Circuits
};
// Teclas de un teclado o de un mando. La actividad traduce los códigos de Android.
// Main es el botón A del mando: acepta en los menús y, en carrera, usa el objeto con
// aceleración automática o acelera con la manual.
enum class Key { Left, Right, Up, Down, Accept, Cancel, Drift, Brake, Gas, Item, Pause, Main, Count };
struct Button {
    Act act;
    int value;
    V pos, half;
    bool contains(V p, float pad = 0) const {
        return fabsf(p.x - pos.x) <= half.x + pad && fabsf(p.z - pos.z) <= half.z + pad;
    }
};
struct Pointer {
    Act which = Act::Nil;
    int arg = 0;
    V pos{}, down{};
};
class Game {
  public:
    Screen screen;
    Camera camera;
    Canvas ui;
    Mesh mobile, shadows, ghost;
    // Rivales dibujados con el modelo simple: el cambio lleva histéresis para no alternar.
    array<bool, pilots> simpleKart{};
    Track home;
    Scene land;
    Track preview;
    Race race;
    // Estado de los karts antes del último paso. El dibujo lo mezcla con el actual.
    array<Racer, pilots> past{};
    float between = 1;
    Profile profile;
    Page page = Page::Home, previous = Page::Home, settingsParent = Page::Home;
    Mode mode = Mode::Quick;
    vector<Button> buttons;
    array<Pointer, 32> fingers{};
    // Dedos que siguen en la pantalla y dónde, aunque al cambiar de página dejen de contar.
    struct Rest {
        bool on = false;
        V pos{};
    };
    array<Rest, 32> rests{};
    Button hit(V p) const;
    // Tiempo que la pantalla recién abierta desde la meta aún no acepta toques.
    float still = 0;
    float time = 0, since = 0, spin = 0, spinRate = 0, lapFlash = 0, previousBest = 0;
    float accumulator = 0, resumeTime = 0;
    // Tiempo en carrera con el acelerador manual y sin tocar nada.
    float quiet = 0;
    int lesson = 0, cupId = 0, newPaint = -1, blockedPaint = -1;
    // Pinturas desbloqueadas en la última meta, un bit por pintura: pueden llegar varias a la vez.
    unsigned newPaints = 0;
    // Última fila de ajustes tocada, para explicarla al pie. No se guarda en el perfil.
    Act settingsRow = Act::Nil;
    bool dirty = false, record = false, fromRace = false, useTap = false;
    // Ya se ha enseñado el resultado final de la copa que acaba de terminar.
    bool cupSeen = false;
    // Hay trazadas de fantasma que aún no están en su fichero.
    bool ghostsDirty = false;
    // El guardado recibido no se ha podido leer: la actividad aparta una copia.
    bool unreadable = false;
    // La página de confirmación sirve para salir y para reiniciar la carrera.
    bool resetting = false;
    // Teclas mantenidas y botón resaltado al navegar los menús sin tocar la pantalla.
    array<bool, int(Key::Count)> keys{};
    bool keyFocus = false;
    Act focusAct = Act::Nil;
    int focusValue = 0;
    vector<Event> sounds;
    uint32_t seed = 97731;
    void init(const vector<uint8_t>& data = {}, const vector<uint8_t>& replays = {});
    void resize(Screen s);
    void step(float dt);
    void change(Page to);
    void action(Act a, int value = 0);
    void pause();
    bool back();
    void touch(int state, int id, float x, float y);
    void touchPx(int state, int id, float x, float y);
    void key(Key k, bool down);
    const Button* focused() const;
    void focusDefault();
    void cancel();
    bool held(Act a) const;
    Drive control() const;
    Racer shown(int i) const;
    const Button* find(Act a, int value = 0) const;
    void begin(bool tutorial = true);
    void finish();
    void layout();
    void draw();
    void sceneIntro();
    void sceneRace();
    void sceneMenu();
    bool initGraphics(Render& renderer);
    void frame(Render& renderer);
    int targetScene() const;
    bool runningScene() const;
    void effect(Sound sound, float volume = 1);
    // Si la escena de la meta celebra una victoria: de la carrera, del récord o de la copa entera.
    bool triumph() const;
    void select(int track);

  private:
    void startCup();
    void openGarage();
    void restart();
};
} // namespace kart
