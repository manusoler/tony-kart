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
    Mute
};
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
    float time = 0, since = 0, spin = 0, spinRate = 0, lapFlash = 0, previousBest = 0;
    float accumulator = 0, resumeTime = 0;
    int lesson = 0, cupId = 0, newPaint = -1, blockedPaint = -1;
    bool dirty = false, record = false, fromRace = false, useTap = false;
    vector<Event> sounds;
    uint32_t seed = 97731;
    void init(const vector<uint8_t>& data = {});
    void resize(Screen s);
    void step(float dt);
    void change(Page to);
    void action(Act a, int value = 0);
    void pause();
    bool back();
    void touch(int state, int id, float x, float y);
    void touchPx(int state, int id, float x, float y);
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
    void select(int track);

  private:
    void startCup();
    void openGarage();
    void restart();
};
} // namespace kart
