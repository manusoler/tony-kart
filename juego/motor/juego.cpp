#include "juego.h"
namespace kart {
void Game::init(const vector<uint8_t>& data, const vector<uint8_t>& replays) {
    unreadable = !profile.load(data) && !data.empty();
    // Un perfil de una versión anterior trae las trazadas dentro: pasan a su fichero en el
    // primer guardado. Las del fichero solo completan los récords que no la traen.
    for (const auto& g : profile.best)
        ghostsDirty = ghostsDirty || !g.data.empty();
    dirty = ghostsDirty;
    profile.attach(replays);
    home.create(0);
    preview.create(profile.route);
    cupId = profile.route / 4;
    page = Page::Home;
    layout();
}
void Game::resize(Screen s) {
    // Android repite los márgenes sin que cambien: eso no debe soltar los mandos.
    const Screen& o = screen;
    if (s.width == o.width && s.height == o.height && s.px == o.px && s.L == o.L && s.R == o.R &&
        s.T == o.T && s.B == o.B)
        return;
    screen = s;
    // Los toques se pierden con la pantalla anterior. Las teclas y la palanca siguen pulsadas.
    auto held = keys;
    cancel();
    rests = {};
    keys = held;
    layout();
}
void Game::effect(Sound sound, float vol) {
    if (profile.sound && sounds.size() < 64)
        sounds.push_back({sound, vol});
}
void Game::cancel() {
    fingers = {};
    keys = {};
    useTap = false;
    spinRate = 0;
}
bool Game::held(Act a) const {
    for (const auto& f : fingers)
        if (f.which == a)
            return true;
    auto down = [&](Key k) { return keys[int(k)]; };
    switch (a) {
        case Act::Left:
            return down(Key::Left);
        case Act::Right:
            return down(Key::Right);
        case Act::Gas:
            return down(Key::Gas) || down(Key::Up) || down(Key::Main);
        case Act::Brake:
            return down(Key::Brake) || down(Key::Down) || down(Key::Cancel);
        case Act::Drift:
            return down(Key::Drift);
        default:
            return false;
    }
}
const Button* Game::focused() const {
    if (!keyFocus || focusAct == Act::Nil)
        return nullptr;
    return find(focusAct, focusValue);
}
// El botón más grande es la acción principal. Entre iguales gana «Volver» y luego el último.
void Game::focusDefault() {
    auto pick = [&](Act a, int v) {
        if (!find(a, v))
            return false;
        focusAct = a;
        focusValue = v;
        return true;
    };
    // Donde el botón mayor no es la acción principal, se indica cuál lo es.
    if (page == Page::Modes && pick(Act::PickMode, 0))
        return;
    if (page == Page::Garage && pick(Act::Back, 1))
        return;
    if (page == Page::Cups && (pick(Act::ResumeCup, 0) || pick(Act::Start, 0)))
        return;
    if (page == Page::Options) {
        // En ajustes, la primera fila.
        const Button* top = nullptr;
        for (const auto& b : buttons)
            if (b.act != Act::Back && (!top || b.pos.z < top->pos.z - 1 ||
                                       (fabsf(b.pos.z - top->pos.z) <= 1 && b.pos.x < top->pos.x)))
                top = &b;
        if (top && pick(top->act, top->value))
            return;
    }
    const Button* best = nullptr;
    float area = 0;
    for (const auto& b : buttons) {
        if (b.act == Act::Rotate || b.act == Act::Nil)
            continue;
        float size = b.half.x * b.half.z;
        bool wins = !best || size > area * 1.02f || (size > area * .98f && best->act != Act::Back);
        if (wins) {
            best = &b;
            area = std::max(area, size);
        }
    }
    focusAct = best ? best->act : Act::Nil;
    focusValue = best ? best->value : 0;
}
void Game::key(Key k, bool down) {
    if (int(k) < 0 || k >= Key::Count)
        return;
    keys[int(k)] = down;
    quiet = 0;
    if (!down)
        return;
    if (page == Page::Running) {
        if (k == Key::Item || k == Key::Accept || (k == Key::Main && profile.automatic))
            useTap = true;
        if (k == Key::Pause) {
            auto held = keys;
            pause();
            keys = held;
        }
        return;
    }
    // La tecla del objeto o del freno al cruzar la meta no debe saltarse los resultados.
    if ((page == Page::Finish && since < finishGuard) || still > 0)
        return;
    if (k == Key::Cancel || (k == Key::Pause && page != Page::Pause)) {
        if (page != Page::Home)
            action(Act::Back);
        return;
    }
    if (k == Key::Pause) {
        action(Act::Resume);
        return;
    }
    const Button* now = focused();
    if (!now) {
        // La primera tecla solo enseña dónde está el foco.
        keyFocus = true;
        focusDefault();
        layout();
        return;
    }
    if (k == Key::Accept || k == Key::Item || k == Key::Main) {
        Button b = *now;
        action(b.act, b.value);
        return;
    }
    V way = k == Key::Left ? V{-1, 0} : k == Key::Right ? V{1, 0} : k == Key::Up ? V{0, -1} : V{0, 1};
    if (k != Key::Left && k != Key::Right && k != Key::Up && k != Key::Down)
        return;
    const Button* next = nullptr;
    float best = 1e9f;
    for (const auto& b : buttons) {
        if (&b == now || b.act == Act::Rotate || (b.act == now->act && b.value == now->value))
            continue;
        float dx = b.pos.x - now->pos.x, dz = b.pos.z - now->pos.z;
        float along = dx * way.x + dz * way.z, across = fabsf(dx * way.z) + fabsf(dz * way.x);
        // El borde más cercano cuenta más que el centro en botones anchos.
        float reach = along - (way.x ? b.half.x + now->half.x : b.half.z + now->half.z);
        float side = std::max(0.f, across - (way.x ? b.half.z + now->half.z : b.half.x + now->half.x));
        // Un botón que no queda ni enfrente ni más allá del borde en esa dirección está en
        // otra fila: se llega a él con la tecla perpendicular.
        if (along <= 1 || (side > 0 && (reach < 0 || across > along)))
            continue;
        float score = std::max(0.f, reach) + side * 2.5f + across * .35f + along * .05f;
        if (score < best) {
            best = score;
            next = &b;
        }
    }
    if (next) {
        focusAct = next->act;
        focusValue = next->value;
        effect(Sound::Click, .5f);
        layout();
    }
}
const Button* Game::find(Act a, int val) const {
    for (auto& b : buttons)
        if (a == b.act && b.value == val)
            return &b;
    return nullptr;
}
void Game::change(Page p) {
    // Los dedos se sueltan al cambiar de pantalla. Una tecla mantenida sigue pulsada.
    auto held = keys;
    cancel();
    keys = held;
    // Al cancelar el borrado de una copa, el foco vuelve al botón principal y no a la flecha.
    if (page == Page::Replace && p == Page::Cups)
        focusAct = Act::Nil;
    page = p;
    since = still = 0;
    quiet = 0;
    layout();
    // Quien ya tenía el pulgar en un mando al empezar o al seguir conduce sin tener que moverlo.
    if (page == Page::Running)
        for (size_t i = 0; i < rests.size(); i++) {
            const Act a = rests[i].on ? hit(rests[i].pos).act : Act::Nil;
            if (a == Act::Left || a == Act::Right || a == Act::Gas || a == Act::Brake || a == Act::Drift)
                fingers[i] = {a, 0, rests[i].pos, rests[i].pos};
        }
}
void Game::select(int route) {
    if (preview.id != route)
        preview.create(route);
    dirty = dirty || profile.route != route;
    profile.route = route;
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
    std::copy(std::begin(race.k), std::end(race.k), past.begin());
    between = 1;
    profile.starts++;
    previousBest = profile.best[track].time;
    record = false;
    newPaint = -1;
    newPaints = 0;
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
    cupSeen = false;
    const int pos = race.position(), id = race.track.id;
    array<bool, 8> old{};
    for (int j = 4; j < 8; j++)
        old[j] = profile.unlocked(j);
    if (mode == Mode::Clock) {
        auto& best = profile.best[id];
        if ((!best.time || race.finishTime < best.time) && race.finishTime <= 1800) {
            best = race.record;
            record = true;
            ghostsDirty = true;
        }
        effect(record ? Sound::Win : Sound::Done);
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
        if (!old[j] && profile.unlocked(j)) {
            newPaint = j;
            newPaints |= 1u << j;
        }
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
    // Los resultados recién mostrados tampoco se saltan con el atrás del sistema.
    if (page == Page::Finish && since < finishGuard)
        return false;
    action(Act::Back);
    return false;
}
void Game::action(Act a, int v) {
    if (a == Act::Nil)
        return;
    if (a != Act::Use && a != Act::Rotate && a != Act::Sound && a != Act::Mute)
        effect(Sound::Click);
    auto& p = profile;
    // Ajustes explica al pie la última fila tocada.
    if (a == Act::Options)
        settingsRow = Act::Nil;
    else if (a == Act::Automatic || a == Act::Aid || a == Act::Mirror || a == Act::Music || a == Act::Sound ||
             a == Act::Ghost)
        settingsRow = a;
    switch (a) {
        case Act::Back:
            switch (page) {
                case Page::Home:
                    break;
                case Page::Intro:
                case Page::Running: {
                    // Las teclas y la palanca siguen pulsadas, como con el botón de pausa.
                    auto held = keys;
                    pause();
                    keys = held;
                    break;
                }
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
                    // Atrás deshace un paso. Desde el primero vuelve a la pantalla anterior
                    // sin dar el tutorial por visto ni empezar la carrera.
                    if (lesson > 0) {
                        lesson--;
                        since = 0;
                    } else if (!fromRace)
                        change(Page::Home);
                    else
                        change(mode == Mode::Cup ? Page::Cups : Page::Pick);
                    break;
                case Page::Pick:
                case Page::Cups:
                    change(Page::Modes);
                    break;
                case Page::Standings:
                    change(Page::Finish);
                    // La guarda de los resultados solo protege la llegada desde la carrera.
                    since = finishGuard;
                    break;
                default:
                    // Nadie se va de una copa terminada sin ver en qué puesto ha quedado.
                    if (page == Page::Finish && mode == Mode::Cup && p.cup[cupId].finished() && !cupSeen)
                        action(Act::Places);
                    else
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
                // La copa a medias aparece elegida si la otra no lo está: «Continuar» queda a la vista.
                if (!p.cup[cupId].running() && p.cup[!cupId].running())
                    cupId = !cupId;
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
        case Act::Mute: {
            // El altavoz de la portada calla o devuelve la música y los efectos a la vez.
            // Al devolverlo vuelve lo que sonaba: quien juega sin música sigue sin ella.
            if (p.sound || p.music) {
                p.mutedSound = p.sound;
                p.mutedMusic = p.music;
                p.sound = p.music = false;
            } else {
                const bool known = p.mutedSound || p.mutedMusic;
                p.sound = !known || p.mutedSound;
                p.music = !known || p.mutedMusic;
            }
            effect(Sound::Click);
            dirty = true;
            break;
        }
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
            // La flecha anulada depende de la ayuda: al cambiarla se empieza de cero.
            race.k[0].forgive();
            dirty = true;
            break;
        case Act::Ghost:
            p.ghost = !p.ghost;
            dirty = true;
            break;
        case Act::Mirror:
            p.mirror = !p.mirror;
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
        case Act::Pause: {
            // El dedo no suelta la palanca: quien la mantiene sigue girando al volver.
            auto held = keys;
            pause();
            keys = held;
            break;
        }
        case Act::Resume:
            resumeTime = race.start ? 0 : 1.55f;
            change(Page::Running);
            break;
        case Act::Reset:
            // Una carrera ya empezada no se pierde con un toque desviado.
            if (page == Page::Pause && race.timer > 0) {
                resetting = true;
                change(Page::Retire);
            } else
                restart();
            break;
        case Act::Replay:
            restart();
            break;
        case Act::Circuits:
            // De la meta a la selección de circuito sin pasar por la portada.
            select(p.route);
            change(Page::Pick);
            still = doubleGuard;
            break;
        case Act::Recover:
            race.recover();
            past[0] = race.k[0];
            action(Act::Resume);
            break;
        case Act::Retire:
            resetting = false;
            change(Page::Retire);
            break;
        case Act::Confirm:
            if (page == Page::Replace)
                startCup();
            else if (resetting) {
                resetting = false;
                restart();
            } else if (race.mode == Mode::Cup)
                change(Page::Home);
            else
                // Quien deja una carrera suelta suele querer otro circuito u otra dificultad.
                action(Act::Circuits);
            break;
        case Act::Menu:
            change(Page::Home);
            break;
        case Act::Places:
            change(Page::Standings);
            cupSeen = true;
            // Un doble toque no debe saltarse la clasificación.
            still = doubleGuard;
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
// El paso fijo de 120 Hz no coincide con el ritmo de la pantalla. Mezclar los dos
// últimos estados evita que el avance visible alterne entre uno y tres pasos.
Racer Game::shown(int i) const {
    Racer r = race.k[i];
    const Racer& a = past[i];
    r.s = mix(a.s, r.s, between);
    r.d = mix(a.d, r.d, between);
    r.speed = mix(a.speed, r.speed, between);
    r.yaw = mix(a.yaw, r.yaw, between);
    r.slip = mix(a.slip, r.slip, between);
    r.steer = mix(a.steer, r.steer, between);
    r.lean = mix(a.lean, r.lean, between);
    r.wheel = lerpAngle(a.wheel, r.wheel, between);
    r.height = mix(a.height, r.height, between);
    r.up = mix(a.up, r.up, between);
    return r;
}
void Game::touchPx(int state, int id, float x, float y) {
    touch(state, id, x / screen.px, y / screen.px);
}
Button Game::hit(V p) const {
    for (auto it = buttons.rbegin(); it != buttons.rend(); it++)
        if (it->contains(p))
            return *it;
    // En carrera, el margen de los mandos y la franja hasta el borde físico de la
    // pantalla cuentan para el mando de conducción más cercano.
    Button near{Act::Nil, 0, {}, {}};
    if (page == Page::Running) {
        const float padX = 34 + std::max(screen.L, screen.w - screen.R);
        const float padZ = 40 + screen.h - screen.B;
        float best = 1;
        for (const auto& b : buttons) {
            if (b.act != Act::Left && b.act != Act::Right && b.act != Act::Gas && b.act != Act::Brake &&
                b.act != Act::Drift)
                continue;
            float dx = std::max(0.f, fabsf(p.x - b.pos.x) - b.half.x) / padX;
            float dz = std::max(0.f, fabsf(p.z - b.pos.z) - b.half.z) / padZ;
            if (std::max(dx, dz) <= best) {
                best = std::max(dx, dz);
                near = b;
            }
        }
    }
    return near;
}
void Game::touch(int state, int id, float x, float y) {
    if (state == 3) {
        // El sistema retira los toques. Las teclas y la palanca siguen pulsadas.
        fingers = {};
        rests = {};
        spinRate = 0;
        return;
    }
    if (id < 0 || id >= int(fingers.size()) || !std::isfinite(x) || !std::isfinite(y))
        return;
    V p{x, y};
    Pointer& f = fingers[id];
    // El sistema anula solo este toque, por ejemplo al reconocer la palma: se suelta sin pulsar nada.
    if (state == 4) {
        f = {};
        rests[id] = {};
        return;
    }
    rests[id] = {state != 1, p};
    quiet = 0;
    // Al tocar la pantalla desaparece el resaltado del teclado.
    if (state == 0)
        keyFocus = false;
    if (state == 0) {
        // Los resultados aparecen bajo los mandos de carrera. Un toque que iba al derrape o
        // al freno no debe pulsar «Repetir».
        if ((page == Page::Finish && since < finishGuard) || still > 0) {
            f = {};
            return;
        }
        auto b = hit(p);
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
            auto a = hit(p).act;
            // Un pulgar que resbala desde otro mando no gasta el objeto: tiene que entrar en el
            // botón dibujado, y que haya algo que usar.
            if (a == Act::Use && f.which != Act::Use && f.which != Act::Nil) {
                const Button* use = find(Act::Use);
                if (race.k[0].item == None || !use || (p - use->pos).len() > use->half.x * .86f)
                    a = f.which;
            }
            if (a == Act::Use && f.which != Act::Use)
                useTap = true;
            if (a != Act::Pause && f.which != Act::Pause)
                f.which = a;
        }
        f.pos = p;
    } else if (state == 1) {
        auto b = hit(p);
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
    still = std::max(0.f, still - dt);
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
    // Nadie conduce: ni dedos ni teclas, y con el acelerador manual el kart no avanza solo.
    // Con el automático la carrera termina por sí misma.
    bool touched = std::any_of(keys.begin(), keys.end(), [](bool down) { return down; });
    for (const auto& f : fingers)
        touched = touched || f.which != Act::Nil;
    quiet = touched || profile.automatic ? 0 : quiet + dt;
    if (quiet >= idlePause) {
        pause();
        return;
    }
    accumulator += dt;
    constexpr float tick = 1.f / 120;
    while (accumulator >= tick && !race.ended) {
        std::copy(std::begin(race.k), std::end(race.k), past.begin());
        race.tick(tick, control());
        accumulator -= tick;
        const auto& player = race.k[0];
        // Un toque durante la ruleta o un trompo no se pierde: el objeto sale en cuanto puede.
        useTap = useTap && player.item != None && (player.take > 0 || player.spin > 0);
    }
    between = race.ended ? 1 : sat(accumulator / tick);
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
    // El garaje abierto al elegir circuito se dibuja sobre ese escenario, ya cargado.
    if (page == Page::Garage && (previous == Page::Pick || previous == Page::Cups))
        return preview.id;
    if (page == Page::Home || page == Page::Garage || page == Page::Modes || page == Page::Records ||
        page == Page::Learn || page == Page::Options)
        return 0;
    return preview.id;
}
} // namespace kart
