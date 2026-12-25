#include "juego.h"
namespace kart {
namespace {
void bubble(Mesh& m, float time, Color c) {
    Pose p = m.pose;
    for (int j = 0; j < 3; j++) {
        m.pose = p.moved({0, 1.08f, 0}).yaw(time * 2.7f + j * TAU / 3).pitch(1.13f);
        torus(m, {}, 1.755f, .027f, c, 22, Luz);
    }
    m.pose = p;
}
void tomato(Mesh& m) {
    m.ball({}, {.535f, .448f, .48f}, 0xff3527, 10, 6, Pintura);
    for (int j = 0; j < 5; j++)
        m.rod({0, .429f, 0}, at(fwd(TAU * j / 5) * .406f, .406f), .119f, .018f, 0x4ba826, 5);
    m.rod({0, .43f, 0}, {.071f, .634f, 0}, .073f, .044f, 0x468f23, 6);
}
void prize(Mesh& m, Pose p, float time) {
    m.pose = p.yaw(PI * .15f + sinf(time * 3) * .295f).roll(.083f * sinf(time * 2));
    // Con fondo: en las cuestas las cajas se ven desde abajo.
    m.roundBox({}, {1.35f, 1.35f, 1.35f}, .237f, 0x117ecf, Pintura, 1, true);
    m.roundBox({0, -.021f, 0}, {1.391f, .991f, 1.41f}, .241f, 0x183578, Pintura, 1, true);
    for (int j = 0; j < 4; j++) {
        m.pose = m.pose.yaw(PI * .5f);
        m.label({0, .021f, .711f}, "?", .722f, .687f, 0xffef6a);
    }
    m.roundBox({0, .662f, 0}, {1.42f, .094f, 1.42f}, .229f, 0x42ffef, Luz);
    m.roundBox({0, -.633f, 0}, {1.42f, .094f, 1.42f}, .229f, 0xffce44, Luz, 1, true);
    m.pose = {};
}
void trails(Mesh& m, Pose pose, const Racer& r, float time) {
    if (r.drift > 0 || r.boost > 0) {
        for (float sign : {-1.f, 1.f})
            for (int j = 0; j < 9; j++) {
                float a = fmodf(time * 2.46f + .1387f * j, 1.f);
                V3 pos = pose({sign * (.918f + .46f * a),
                               .201f + .674f * sinf(PI * a) * (.51f + .361f * cosf(j * 11)), 1.f + a * 2.2f});
                Color c = r.boost > 0        ? 0xffd041
                          : r.drift >= 1.35f ? 0xff60b4
                          : r.drift > .46f   ? 0x33e8ff
                                             : 0xffe6c6;
                m.rod(pos, pos + pose.z * .256f, .068f, .012f, c, 4, Luz);
            }
    }
    if (r.boost > 0 || r.magnet > 0) {
        for (int j = 0; j < 15; j++) {
            float f = fmodf(time * 3.1f + j * .3471f, 1.f);
            V3 p = pose({(j % 2 ? 1.f : -1.f) * (1.33f + .032f * j), .206f + .061f * j, -2.f + f * 6.264f});
            m.rod(p, p + pose.z * .982f, .013f, .004f, r.magnet > 0 ? 0xff63ec : 0xfff7a8, 4, Luz);
        }
    }
    if (r.spin > 0) {
        for (int j = 0; j < 5; j++) {
            float t = 8 * time + j * TAU / 5;
            star3(m, pose({sinf(t), 2.42f + .213f * sinf(t * 2), cosf(t)}), .172f, 0xffd62d);
        }
    }
}
} // namespace
void Game::sceneIntro() {
    // Breves travellings en el escenario de la carrera. Los puntos de vista miran al
    // segundo hito de cada zona para complementar el encuadre del selector.
    struct View {
        V3 origin, end, focus;
        float angle;
    };
    constexpr View tours[tracks] = {{{47, 19, 155}, {81, 12, 141}, {125, 6, 92}, 42},
                                    {{111, 18, -134}, {76, 11, -129}, {69, 10, -91}, 44},
                                    {{-98, 31, -52}, {-132, 26, -32}, {-183, 22, -65}, 41},
                                    {{149, 39, 68}, {118, 33, 49}, {88, 12, -27}, 43},
                                    {{35, 24, -106}, {20, 17, -110}, {-15, 13, -135}, 47},
                                    {{25, 16, 134}, {51, 10, 135}, {61, 13, 88}, 46},
                                    {{86, 39, -74}, {52, 33, -87}, {11, 24, -152}, 42},
                                    {{-48, 42, -36}, {-42, 30, -54}, {-109, 32, -122}, 41}};
    auto& t = race.track;
    const auto& shot = tours[t.id];
    float k = sat(since / introDuration);
    camera = {};
    camera.p = mix(shot.origin, shot.end, k);
    camera.aim = shot.focus;
    camera.fov = shot.angle + 2.5f * k;
    attractions(mobile, t, time, camera.p);
}
void Game::sceneRace() {
    auto& t = race.track;
    array<Racer, pilots> karts;
    for (int i = 0; i < race.count; i++)
        karts[i] = shown(i);
    auto level = [&](const Racer& r) { return std::max(r.height, t.rampHeight(r.s, r.d)); };
    const auto& player = karts[0];
    // Tiempo que el dibujo va por detrás del último paso de la simulación.
    const float late = race.timer > 0 ? (1 - between) / 120 : 0;
    auto center = t.get(player.s);
    float h = level(player);
    float intro = smooth((race.start - 1.42f) / 1.93f);
    const bool victory = page == Page::Finish || page == Page::Standings;
    float speed = sat(player.speed / 32.f), turbo = smooth(player.boost * 2.3f),
          steer = player.yaw + player.slip;
    Pose base = center.frame(player.d);
    V forward = fwd(center.yaw + .21f * steer);
    V3 focus = center.pos(player.d, 1.12f + h);
    camera = {};
    if (victory) {
        float a = center.yaw + PI + .55f + .09f * sinf(since * .9f);
        camera.p = focus - at(fwd(a) * 6.27f, -1.47f);
        camera.aim = focus;
        camera.fov = 39;
        float w = std::min(1490.f, screen.R - screen.L);
        camera.offset = (screen.L + screen.R - .486f * w) / screen.w - 1;
    } else {
        float behind = 6.03f + .68f * speed + intro * 4.4f;
        V3 look = at(forward, center.grade);
        camera.p =
            center.pos(player.d * .917f, 3.368f + speed * .25f + intro * 4.83f + h * .618f) - look * behind;
        auto future = t.get(player.s + 13);
        V3 next = future.pos(player.d * .62f);
        camera.aim = mix(center.pos(player.d, 1.211f + h * .65f) + look * 3.351f,
                         next + Y * (1.51f + h * .56f), .112f);
        // Incluir la parte alta del monumento manteniendo el siguiente giro a la vista.
        for (auto v : places[t.id]) {
            float ds = t.delta(v.s, player.s);
            float view = smooth((88 - ds) / 42) * smooth((ds + 6) / 31) * (1 - intro);
            camera.aim += Y * (.517f * view);
            camera.offset -= .088f * v.side * view;
        }
        camera.fov = 55.8f + speed * 2.96f + turbo * 6.f + intro * 5.31f;
        // Un golpe contra el muro sacude la cámara un cuarto de segundo.
        float jolt = sat((player.bump - .35f) * 4);
        camera.p += Y * (.2f * jolt * sinf(player.bump * 58));
        camera.subject = focus;
        camera.guard = .211f;
        camera.floor = center.pos(player.d, 0).y;
    }
    attractions(mobile, t, time, camera.p);
    if (race.mode != Mode::Clock && !victory) {
        for (int i = 0; i < 15; i++)
            if (!race.cooldown[i]) {
                auto a = t.boxes[i];
                float delta = t.delta(a.s, player.s);
                if (delta < -6 || delta > 125)
                    continue;
                auto p = t.get(a.s);
                shadows.pose = p.frame(a.d, .052f);
                shadows.ground({}, 1.79f, 1.88f, 0x121e41, Sombra);
                prize(mobile, Pose{p.pos(a.d, 1.2f + .135f * sinf(3.21f * time + i))}.yaw(p.yaw), time + i);
            }
        for (const auto& shot : race.shots) {
            mobile.pose =
                t.get(shot.s - late * 48).frame(shot.d, 1.022f + .22f * sinf(time * 18)).roll(time * 6);
            tomato(mobile);
            for (int j = 0; j < 6; j++)
                mobile.ball({0, .1f * sinf(j * 3), .562f + j * .341f}, {.114f, .107f, .19f}, 0xffce44, 5, 3,
                            Luz);
        }
        for (const auto& oil : race.oil) {
            mobile.pose = t.get(oil.s).frame(oil.d, .073f);
            mobile.ball({}, {1.394f, .031f, 1.088f}, 0x211c39, 12, 4, Goma);
            for (int j = 0; j < 6; ++j)
                mobile.ball(at(fwd(j) * 1.12f), {.463f, .033f, .421f}, 0x211c39, 7, 3, Goma);
            // El centro brilla para distinguirse del asfalto también de noche.
            mobile.ball({0, .04f, 0}, {.923f, .026f, .669f}, 0x9a58e0, 10, 3, Luz);
            mobile.ball({-.28f, .058f, .16f}, {.3f, .02f, .2f}, 0xe9d6ff, 7, 3, Luz);
        }
    }
    mobile.pose = {};
    for (int i = 0; i < race.count; i++) {
        const auto& r = karts[i];
        auto& mesh = mobile;
        float ds = t.delta(r.s, player.s);
        if (i && (victory || ds < -9 || ds > 155))
            continue;
        float height = level(r);
        auto p = t.get(r.s);
        float tilt = height > .008f ? std::clamp(r.up * .029f, -.21f, .171f) : 0;
        if (t.rampHeight(r.s, r.d) > .02f)
            tilt = .146f;
        float recoil = sinf(PI * r.kick / .27f);
        Pose body = p.frame(r.d, height - .093f * recoil);
        float yaw = r.yaw + r.slip;
        if (r.spin > 0)
            yaw += smooth(r.spin / .61f) * TAU;
        if (victory)
            yaw = 0;
        body = body.yaw(yaw).pitch(tilt).roll(r.height > 0 ? .05f * sinf(r.air * 6) : 0);
        mesh.pose = body;
        int first = int(mesh.indices.size());
        Motion animate;
        animate.time = time;
        animate.turn = r.steer;
        animate.spin = r.wheel;
        animate.lean = r.lean;
        animate.speed = sat(r.speed / 32.f);
        animate.boost = victory ? 0 : r.boost;
        animate.air = sat(height * .5f);
        animate.brake = i == 0 && held(Act::Brake) ? 1 : 0;
        const float slack = simpleKart[i] ? -.6f : .6f;
        animate.simple = simpleKart[i] = i && (ds > 9 + slack || ds < -3 - slack);
        // A lo lejos un kart mide unas decenas de píxeles: sobran las piezas de menos de dos.
        // El umbral crece desde cero para que nada desaparezca de golpe.
        animate.tiny = std::max(0.f, .006f * (ds - 40));
        if (victory) {
            animate.cheer = triumph() ? .86f + .14f * sinf(time * 6) : .42f + .24f * sinf(time * 3);
            animate.turn = animate.lean = animate.speed = 0;
        }
        vehicle(mesh, r.driver, r.car, r.paint, animate);
        if (!victory) {
            // La protección se ve mientras dura y parpadea al final.
            if (r.shield > 0 || r.safe > .9f || fmodf(r.safe, .3f) > .15f)
                bubble(mesh, time, r.shield > 0 ? 0x49fff2 : 0xffc239);
            if (r.charge > 0) {
                // El aro marca hasta dónde llegará la bocina que está a punto de sonar.
                mesh.pose = body.moved({0, .32f, 0}).pitch(PI * .5f);
                torus(mesh, {}, rivalHorn, .08f + .03f * sinf(r.charge * 30), 0xffd130, 28);
            }
            if (r.horn > 0) {
                mesh.pose = body.moved({0, .32f, 0}).pitch(PI * .5f);
                torus(mesh, {}, (1.f - r.horn / .5f) * (i ? rivalHorn : hornReach - 1), .071f, 0xffd130, 28);
            }
            mesh.pose = {};
            trails(mesh, body, r, time);
        }
        if (i)
            mesh.cover(first, p.pos(r.d, 1.02f + height), {1.181f, 1.062f, 1.4f});
        mesh.pose = {};
        shadows.pose = p.frame(r.d, t.rampHeight(r.s, r.d) + .065f).yaw(yaw);
        shadows.ground({}, 2.77f + .12f * height, 3.537f, 0x19203a, Sombra);
    }
    if (!victory && race.mode == Mode::Clock && profile.ghost) {
        auto& best = profile.best[t.id];
        if (best.ready() && best.time > race.timer && race.timer > .2f) {
            auto g = best.get(race.timer - late);
            // A la par del jugador se desvanece: encima de su kart lo dejaba a manchas.
            const float apart = hypotf(g.s - player.s, g.d - player.d);
            ghost.veil = smooth((apart - 1.5f) / 2.5f);
            if (fabsf(g.s - player.s) < 140 && ghost.veil > .02f) {
                ghost.pose = t.get(g.s).frame(g.d, g.h).yaw(g.yaw);
                Motion a;
                a.time = time;
                a.simple = true;
                a.spin = g.s * .31f;
                vehicle(ghost, best.driver, best.car, best.paint, a);
                for (auto& v : ghost.vertices) {
                    auto c = v.color;
                    Color src = ((c & 255) << 16) | (c & 0xff00) | ((c >> 16) & 255);
                    v.color = pack(blend(src, 0x66fffa, .76f), Luz);
                }
            }
        }
    }
    if (victory && triumph()) {
        mobile.pose = base;
        for (int j = 0; j < 63; j++) {
            float t1 = time + j * 7.317f;
            V3 pos = {3.77f * sinf(t1 * .83f), 4.6f - fmodf(t1 * 2.51f, 4.6f), 3.081f * cosf(t1 * .57f)};
            mobile.pose = base.moved(pos).roll(t1 * 6).yaw(t1 * 3.15f);
            mobile.face({}, .085f, .206f, itemColors[1 + j % 6], Luz);
        }
    }
}
bool Game::triumph() const {
    // A solas siempre se llega primero: en contrarreloj solo se celebra el récord.
    if (race.mode == Mode::Clock)
        return record;
    // El resultado final celebra la copa, no la última carrera.
    if (page == Page::Standings && profile.cup[cupId].finished())
        return profile.cup[cupId].place() == 1;
    return race.position() == 1;
}
void Game::sceneMenu() {
    camera = {};
    bool garage = page == Page::Garage;
    if (page == Page::Pick || page == Page::Cups || page == Page::Replace) {
        constexpr V3 eyes[] = {{26, 8, 123}, {-29, 14, 145}, {119, 8, 83},  {14, 8, 90},
                               {68, 8, 114}, {12, 10, 121},  {31, 10, 121}, {14, 14, 124}};
        constexpr V3 targets[] = {{94, 3.8f, 132}, {39, 6, 127}, {193, 9, 104}, {76, 15, 62},
                                  {128, 12, 137},  {60, 14, 82}, {87, 15, 82},  {57, 19, 68}};
        int id = preview.id;
        camera.p =
            eyes[id] + V3{2.1f * sinf(since * .44f), .816f * sinf(since * .33f), 1.811f * cosf(.48f * since)};
        camera.aim = targets[id];
        camera.fov = 44;
        camera.offset = (screen.L + screen.R + .524f * std::min(1490.f, screen.R - screen.L)) / screen.w - 1;
        attractions(mobile, preview, time, camera.p);
        return;
    }
    const Track& place = targetScene() == home.id ? home : preview;
    // En la Feria el garaje se aparta de la portada, cuyo cartel quedaba junto al título.
    auto road = place.get(garage && place.id == 3 ? 84.f : 29.f);
    auto p = road.frame();
    auto kart = p;
    float yaw =
        garage ? PI + .54f + spin + .038f * sinf(time * 1.5f) : PI + .627f + .072f * sinf(time * .92f);
    if (garage) {
        mobile.pose = p;
        mobile.cylinder({0, .139f, 0}, 2.562f, .284f, 0x183452, 36);
        mobile.cylinder({0, .242f, 0}, 2.584f, .119f, 0x46efd9, 36, Luz);
        mobile.cylinder({0, .332f, 0}, 2.514f, .119f, 0xe5f4f7, 36);
        kart = p.moved({0, .394f, 0});
    }
    mobile.pose = kart.yaw(yaw);
    Motion motion;
    motion.time = time;
    motion.turn = .122f * sinf(time * 1.331f);
    auto a = profile.chosen;
    float greeting = fmodf(since + (garage ? 0.f : 3.f), 6.2f);
    motion.cheer = .86f * smooth((greeting - .14f) / .49f) * smooth((2.3f - greeting) / .58f);
    vehicle(mobile, a.driver, a.car, a.finish, motion);
    shadows.pose = kart.yaw(yaw);
    shadows.ground({0, .056f, 0}, 2.9f, 3.87f, 0x152338, Sombra);
    bool tall = a.driver == 6;
    camera.p = kart({0, garage ? 2.48f : 1.869f, garage ? (tall ? 8.92f : 7.92f) : 6.25f});
    camera.aim = kart({0, garage ? (tall ? .91f : .65f) : 1.24f, 0});
    camera.fov = garage ? 43.4f : 38.f;
    float w = std::min(1490.f, screen.R - screen.L);
    float mid = (screen.R + screen.L) * .5f + (garage ? -.233f : .218f) * w;
    camera.offset = mid * 2 / screen.w - 1;
    attractions(mobile, place, time, camera.p);
}
void Game::draw() {
    mobile.clear();
    shadows.clear();
    ghost.clear();
    if (page == Page::Intro)
        sceneIntro();
    else if (runningScene())
        sceneRace();
    else
        sceneMenu();
    // Mantener los modelos a escala del área de juego en tabletas y multiventana.
    bool side = page == Page::Garage || page == Page::Home || page == Page::Standings || page == Page::Finish;
    float base = side ? 720.f * std::min(1.f, (screen.R - screen.L) / 1260.f) : 775.f;
    if (screen.h > base)
        camera.fov = 2 * atanf(camera.tangent() * screen.h / base) / DEG;
    layout();
}
bool Game::initGraphics(Render& r) {
    land.create(runningScene() ? race.track : targetScene() == 0 ? home : preview);
    return r.init(land);
}
void Game::frame(Render& r) {
    if (land.id != targetScene()) {
        land.create(runningScene() ? race.track : targetScene() == 0 ? home : preview);
        r.reload(land);
    }
    draw();
    r.frame(camera, screen, mobile, shadows, ui, time, &ghost);
}
} // namespace kart
