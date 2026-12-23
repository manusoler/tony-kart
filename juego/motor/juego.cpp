#include "juego.h"
namespace kart {
void Game::init(const vector<uint8_t>& data) {
    profile.load(data);
    home.create(0);
    preview.create(profile.route);
    cupId = profile.route / 4;
    page = Page::Home;
    layout();
}
void Game::resize(Screen s) {
    screen = s;
    cancel();
    layout();
}
void Game::effect(Sound sound, float vol) {
    if (profile.sound && sounds.size() < 64)
        sounds.push_back({sound, vol});
}
void Game::cancel() {
    fingers = {};
    useTap = false;
    spinRate = 0;
}
bool Game::held(Act a) const {
    for (const auto& f : fingers)
        if (f.which == a)
            return true;
    return false;
}
const Button* Game::find(Act a, int val) const {
    for (auto& b : buttons)
        if (a == b.act && b.value == val)
            return &b;
    return nullptr;
}
void Game::change(Page p) {
    cancel();
    page = p;
    since = 0;
    layout();
}
void Game::select(int route) {
    if (preview.id != route)
        preview.create(route);
    profile.route = route;
    dirty = true;
    since = 0;
}
void Game::openGarage() {
    previous = page;
    spin = 0;
    blockedPaint = -1;
    change(Page::Garage);
}
void Game::startCup() {
    auto& c = profile.cup[cupId];
    c = Cup{};
    c.skill = profile.skill;
    c.entrant = profile.chosen;
    begin();
}
void Game::begin(bool tutorial) {
    auto set = profile.chosen;
    int skill = profile.skill, track = profile.route;
    if (mode == Mode::Cup) {
        const auto& c = profile.cup[cupId];
        track = cupId * 4 + c.next;
        skill = c.skill;
        set = c.entrant;
    }
    seed = 1664525u * seed + 1013904223u + profile.starts;
    race.init(track, mode, skill, profile.aid, set.driver, set.car, set.finish, seed);
    profile.starts++;
    previousBest = profile.best[track].time;
    record = false;
    newPaint = -1;
    fromRace = true;
    lesson = 0;
    accumulator = resumeTime = 0;
    dirty = true;
    change(tutorial ? (profile.tutorial ? Page::Learn : Page::Intro) : Page::Running);
}
void Game::restart() {
    if (mode == Mode::Cup && race.ended) {
        action(Act::NextRound);
        return;
    }
    begin(false);
}
void Game::finish() {
    const int pos = race.position(), id = race.track.id;
    array<bool, 8> old{};
    for (int j = 4; j < 8; j++)
        old[j] = profile.unlocked(j);
    if (mode == Mode::Clock) {
        auto& best = profile.best[id];
        if ((!best.time || race.finishTime < best.time) && race.finishTime <= 1800) {
            best = race.record;
            record = true;
        }
    } else {
        int& best = profile.podium[id];
        if (pos == 1)
            ++profile.wins;
        if (!best || pos < best)
            best = pos;
        if (mode == Mode::Cup) {
            auto& c = profile.cup[cupId];
            c.score(race);
            if (c.next == 4) {
                auto order = c.standings();
                int& med = profile.trophies[cupId][c.skill];
                for (int j = 0; j < 3; j++)
                    if (order[j] == c.entrant.driver && (!med || j + 1 < med))
                        med = j + 1;
            }
        }
    }
    for (int j = 4; j < 8; j++)
        if (!old[j] && profile.unlocked(j))
            newPaint = j;
    dirty = true;
    change(Page::Finish);
}
void Game::pause() {
    if (page == Page::Running || page == Page::Intro) {
        resumeTime = 0;
        change(Page::Pause);
    }
    cancel();
}
bool Game::back() {
    if (page == Page::Home)
        return true;
    action(Act::Back);
    return false;
}
void Game::action(Act a, int v) {
    if (a == Act::Nil)
        return;
    if (a != Act::Use && a != Act::Rotate && a != Act::Sound)
        effect(Sound::Click);
    auto& p = profile;
    switch (a) {
        case Act::Back:
            switch (page) {
                case Page::Home:
                    break;
                case Page::Intro:
                case Page::Running:
                    pause();
                    break;
                case Page::Retire:
                    change(Page::Pause);
                    break;
                case Page::Replace:
                    change(Page::Cups);
                    break;
                case Page::Pause:
                    action(Act::Resume);
                    break;
                case Page::Options:
                    change(settingsParent);
                    break;
                case Page::Garage:
                    change(previous);
                    break;
                case Page::Learn:
                    action(Act::Skip);
                    break;
                case Page::Pick:
                case Page::Cups:
                    change(Page::Modes);
                    break;
                case Page::Standings:
                    change(Page::Finish);
                    break;
                default:
                    change(Page::Home);
                    break;
            }
            break;
        case Act::Play:
            change(Page::Modes);
            break;
        case Act::Garage:
            openGarage();
            break;
        case Act::Options:
            settingsParent = page;
            change(Page::Options);
            break;
        case Act::Records:
            change(Page::Records);
            break;
        case Act::Learn:
            fromRace = false;
            lesson = 0;
            change(Page::Learn);
            break;
        case Act::PickMode:
            mode = Mode(v);
            if (mode == Mode::Cup) {
                select(cupId * 4 + p.cup[cupId].next % 4);
                change(Page::Cups);
            } else
                change(Page::Pick);
            break;
        case Act::Track:
            select(v);
            break;
        case Act::Cup:
            cupId = v;
            select(v * 4 + p.cup[v].next % 4);
            break;
        case Act::Level:
            p.skill = v;
            dirty = true;
            break;
        case Act::ResumeCup:
            begin();
            break;
        case Act::Start:
            if (mode != Mode::Cup)
                begin();
            else if (p.cup[cupId].next > 0 && p.cup[cupId].next < 4)
                change(Page::Replace);
            else
                startCup();
            break;
        case Act::Choose:
            p.chosen.driver = v;
            since = 0;
            blockedPaint = -1;
            dirty = true;
            spin = 0;
            break;
        case Act::Model:
            p.chosen.car = v;
            blockedPaint = -1;
            dirty = true;
            spin = 0;
            break;
        case Act::Paint:
            if (p.unlocked(v)) {
                p.chosen.finish = v;
                blockedPaint = -1;
                dirty = true;
            } else
                blockedPaint = v;
            break;
        case Act::Rotate:
            break;
        case Act::Sound:
            p.sound = !p.sound;
            effect(Sound::Click);
            dirty = true;
            break;
        case Act::Music:
            p.music = !p.music;
            dirty = true;
            break;
        case Act::Automatic:
            p.automatic = !p.automatic;
            dirty = true;
            break;
        case Act::Aid:
            p.aid = v;
            race.aid = v;
            dirty = true;
            break;
        case Act::Ghost:
            p.ghost = !p.ghost;
            dirty = true;
            break;
        case Act::Skip:
            p.tutorial = false;
            dirty = true;
            change(fromRace ? Page::Intro : Page::Home);
            break;
        case Act::Grid:
            change(Page::Running);
            break;
        case Act::Next:
            if (++lesson > 2)
                action(Act::Skip);
            else
                since = 0;
            break;
        case Act::Pause:
            pause();
            break;
        case Act::Resume:
            resumeTime = race.start ? 0 : 1.55f;
            change(Page::Running);
            break;
        case Act::Reset:
        case Act::Replay:
            restart();
            break;
        case Act::Recover:
            race.recover();
            action(Act::Resume);
            break;
        case Act::Retire:
            change(Page::Retire);
            break;
        case Act::Confirm:
            if (page == Page::Replace)
                startCup();
            else
                change(Page::Home);
            break;
        case Act::Menu:
            change(Page::Home);
            break;
        case Act::Places:
            change(Page::Standings);
            break;
        case Act::NextRound:
            if (p.cup[cupId].next < 4)
                begin();
            else
                change(Page::Home);
            break;
        case Act::Use:
            useTap = true;
            break;
        default:
            break;
    }
    layout();
}
Drive Game::control() const {
    bool brake = held(Act::Brake);
    bool drift = held(Act::Drift);
    return {float(int(held(Act::Right)) - int(held(Act::Left))),
            (profile.automatic || held(Act::Gas) || drift) ? 1.f : 0.f, brake, drift, useTap};
}
void Game::touchPx(int state, int id, float x, float y) {
    touch(state, id, x / screen.px, y / screen.px);
}
void Game::touch(int state, int id, float x, float y) {
    if (state == 3) {
        cancel();
        return;
    }
    if (id < 0 || id >= int(fingers.size()) || !std::isfinite(x) || !std::isfinite(y))
        return;
    V p{x, y};
    Pointer& f = fingers[id];
    auto hit = [&]() -> Button {
        for (auto it = buttons.rbegin(); it != buttons.rend(); it++)
            if (it->contains(p))
                return *it;
        return {Act::Nil, 0, {}, {}};
    };
    if (state == 0) {
        auto b = hit();
        f = {b.act, b.value, p, p};
        if (f.which == Act::Use)
            useTap = true;
        if (f.which == Act::Rotate)
            spinRate = 0;
    } else if (state == 2) {
        if (f.which == Act::Rotate) {
            float delta = p.x - f.pos.x;
            spin = wrap(spin - delta * .011f);
            spinRate = std::clamp(-delta * .39f, -6.f, 6.f);
        } else if (page == Page::Running) {
            auto a = hit().act;
            if (a == Act::Use && f.which != Act::Use)
                useTap = true;
            if (a != Act::Pause && f.which != Act::Pause)
                f.which = a;
        }
        f.pos = p;
    } else if (state == 1) {
        auto b = hit();
        auto was = f;
        f = {};
        if (b.act == was.which && b.value == was.arg && b.act != Act::Nil && b.act != Act::Use &&
            (page != Page::Running || b.act == Act::Pause))
            action(b.act, b.value);
    }
}
void Game::step(float dt) {
    dt = std::clamp(dt, 0.f, .2f);
    time += dt;
    since += dt;
    if (page == Page::Intro) {
        if (since >= introDuration)
            change(Page::Running);
        return;
    }
    if (page == Page::Garage && !held(Act::Rotate)) {
        spin = wrap(spin + dt * spinRate);
        spinRate *= expf(-4.81f * dt);
    }
    if (page != Page::Running)
        return;
    if (resumeTime > 0) {
        resumeTime = std::max(0.f, resumeTime - dt);
        return;
    }
    accumulator += dt;
    constexpr float tick = 1.f / 120;
    while (accumulator >= tick && !race.ended) {
        race.tick(tick, control());
        accumulator -= tick;
        const auto& player = race.k[0];
        useTap = useTap && player.item != None && player.take > 0;
    }
    for (auto e : race.sounds)
        effect(e.sound, e.power);
    race.sounds.clear();
    if (race.ended)
        finish();
}
bool Game::runningScene() const {
    return page == Page::Intro || page == Page::Running || page == Page::Pause || page == Page::Retire ||
           page == Page::Finish || page == Page::Standings ||
           (page == Page::Options && settingsParent == Page::Pause) || (page == Page::Learn && fromRace);
}
int Game::targetScene() const {
    if (runningScene())
        return race.track.id;
    if (page == Page::Home || page == Page::Garage || page == Page::Modes || page == Page::Records ||
        page == Page::Learn || page == Page::Options)
        return 0;
    return preview.id;
}
} // namespace kart
