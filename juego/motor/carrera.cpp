#include "carrera.h"
namespace kart {
GhostFrame Ghost::get(float t) const {
    if (data.empty())
        return {};
    float at = std::clamp(t / step, 0.f, float(data.size() - 1));
    size_t i = size_t(at);
    const auto& a = data[i];
    const auto& b = data[std::min(data.size() - 1, i + 1)];
    float f = at - float(i);
    return {mix(a.s, b.s, f), mix(a.d, b.d, f), lerpAngle(a.yaw, b.yaw, f), mix(a.h, b.h, f)};
}
void Race::init(int id, Mode m, int skill, int assist, int driver, int car, int paint, uint32_t seed) {
    *this = Race{};
    mode = m;
    level = skill;
    aid = assist;
    count = m == Mode::Clock ? 1 : pilots;
    track.create(id);
    start = 3.35f;
    rng.s = seed ? seed : 1;
    array<int, pilots> ids{};
    for (int i = 0; i < pilots; i++)
        ids[i] = (i + driver) % pilots;
    for (int i = pilots - 1; i > 1; --i)
        std::swap(ids[i], ids[1 + rng.pick(i)]);
    for (int i = 0; i < count; i++) {
        auto& r = k[i];
        r.driver = ids[i];
        r.car = i ? (i + car + id) % cars : car;
        r.paint = i ? 0 : paint;
        int cell = pilots - 1 - i;
        r.s = m == Mode::Clock ? 0.f : -2.6f - 4.85f * (cell / 2) - 1.04f * (cell % 2);
        r.d = m == Mode::Clock ? 0.f : ((cell % 2) ? 2.08f : -2.08f);
        r.target = r.d;
        r.think = .38f + .1f * i;
    }
    record.driver = driver;
    record.car = car;
    record.paint = paint;
    if (m == Mode::Clock)
        record.add(k[0]);
}
int Race::position(int who) const {
    int rank = 1;
    for (int j = 0; j < count; j++) {
        if (j == who)
            continue;
        if (k[who].finish > 0) {
            if (k[j].finish > 0 && (k[j].finish < k[who].finish || (k[j].finish == k[who].finish && j < who)))
                rank++;
        } else if (k[j].finish > 0 || k[j].s > k[who].s || (k[j].s == k[who].s && j < who))
            rank++;
    }
    return rank;
}
array<int, pilots> Race::order() const {
    array<int, pilots> result{};
    for (int i = 0; i < count; i++)
        result[position(i) - 1] = i;
    return result;
}
void Race::boost(int i, float duration) {
    auto& r = k[i];
    if (i == 0 && r.boost < .35f)
        sound(Sound::Turbo);
    // La aceleración aprovecha mejor cada impulso.
    r.boost = std::min(4.5f, r.boost + duration * (1 + (vehicles[r.car].acc - 7) * turboShare));
    r.speed = std::max(r.speed, 12.f);
}
Item Race::pick(int rank) {
    constexpr Item bags[3][12] = {
        {Oil, Shield, Oil, Horn, Shield, Tomato, Oil, Boost, Horn, Shield, Oil, Boost},
        {Tomato, Oil, Horn, Shield, Boost, Tomato, Horn, Magnet, Shield, Tomato, Boost, Boost},
        {Boost, Tomato, Magnet, Horn, Boost, Magnet, Shield, Tomato, Magnet, Boost, Tomato, Boost}};
    return bags[rank <= 2 ? 0 : rank <= 5 ? 1 : 2][rng.pick(12)];
}
void Race::impact(int i, float power) {
    auto& r = k[i];
    if (r.safe > 0 || r.finish)
        return;
    if (r.shield > 0) {
        r.shield = 0;
        r.safe = .85f;
        if (!i)
            sound(Sound::Block);
        return;
    }
    r.spin = .61f * power;
    r.speed *= 1 - .56f * power;
    r.boost = r.magnet = r.drift = 0;
    r.safe = 2.65f;
    if (!i) {
        flash = .17f;
        sound(Sound::Hit);
    }
}
void Race::activate(int i) {
    auto& r = k[i];
    if (!r.item || r.spin > 0 || r.finish > 0 || r.take > 0)
        return;
    switch (r.item) {
        case Boost:
            boost(i, 2.6f);
            break;
        case Shield:
            r.shield = 6.5f;
            if (!i)
                sound(Sound::Block);
            break;
        case Tomato: {
            int target = -1;
            float near = 160;
            for (int j = 0; j < count; j++)
                if (j != i && !k[j].finish) {
                    float ahead = track.delta(k[j].s, r.s);
                    if (ahead > 0 && ahead < near) {
                        target = j;
                        near = ahead;
                    }
                }
            shots.push_back({r.s + 2, r.d, 4.f, i, target});
            if (!i)
                sound(Sound::Fire);
            break;
        }
        case Oil:
            oil.push_back({r.s - 3.1f, r.d, 16, i});
            if (!i)
                sound(Sound::Fire);
            break;
        case Horn:
            r.horn = .48f;
            {
                // Suena la bocina propia y también la del rival que alcanza al jugador.
                // En Paseo las bocinas de los rivales no alcanzan al jugador.
                bool heard = !i;
                for (int j = i && !level ? 1 : 0; j < count; j++)
                    if (j != i && sq(track.delta(k[j].s, r.s)) + sq(k[j].d - r.d) < sq(13.f)) {
                        impact(j, .87f);
                        heard = heard || !j;
                    }
                for (auto& m : shots)
                    if (fabsf(track.delta(m.s, r.s)) < 14)
                        m.life = 0;
                if (heard)
                    sound(Sound::Honk);
            }
            break;
        case Magnet:
            r.magnet = 4.8f;
            if (!i)
                sound(Sound::Magnetic);
            break;
        default:
            break;
    }
    r.item = None;
}
void Race::weapons(float dt) {
    const bool warned = alert > 0;
    alert = 0;
    for (auto& m : shots) {
        m.life -= dt;
        if (m.life <= 0)
            continue;
        m.s += dt * 48;
        if (m.to >= 0) {
            float dist = track.delta(k[m.to].s, m.s);
            m.d = approach(m.d, k[m.to].d, dt * 13);
            if (m.to == 0 && dist > 0 && dist < 31)
                alert = 1;
            if (dist < -3)
                m.to = -1;
        }
        // Un tomate dirigido a otro piloto también avisa si viene por nuestro carril.
        float behind = track.delta(k[0].s, m.s);
        if (m.from != 0 && behind > 0 && behind < 31 && fabsf(m.d - k[0].d) < 2.5f)
            alert = 1;
        for (int j = 0; j < count; j++)
            if (j != m.from && !k[j].finish && fabsf(track.delta(k[j].s, m.s)) < 1.6f &&
                fabsf(k[j].d - m.d) < 1.32f && k[j].height < 1.6f) {
                impact(j);
                m.life = 0;
                break;
            }
    }
    // El aviso suena una vez al aparecer, para quien mira la pista y no el rótulo.
    if (alert > 0 && !warned)
        sound(Sound::Warn);
    for (auto& a : oil) {
        a.life -= dt;
        for (int j = 0; j < count; j++)
            if (!k[j].finish && fabsf(track.delta(k[j].s, a.s)) < 1.42f && fabsf(k[j].d - a.d) < 1.52f &&
                k[j].height < .35f) {
                impact(j, .88f);
                a.life = 0;
                break;
            }
    }
    auto clear = [](auto& v) {
        v.erase(std::remove_if(v.begin(), v.end(), [](auto& o) { return o.life <= 0; }), v.end());
    };
    clear(shots);
    clear(oil);
}
Drive Race::bot(int i, float dt) {
    auto& r = k[i];
    r.think -= dt;
    float gap = k[0].s - r.s;
    float cur = track.curvature(r.s + 6, 21);
    if (r.think <= 0) {
        r.think = rng.range(.48f, 1.08f);
        float lane = rng.range(-2.8f, 2.8f) + std::clamp(cur * 100.f, -2.5f, 2.5f);
        float ahead = 26;
        auto seek = [&](Feature f) {
            float dist = track.delta(f.s, r.s);
            if (dist > 5 && dist < ahead) {
                lane = f.d;
                ahead = dist;
            }
        };
        if (!r.item)
            for (int j = 0; j < 15; j++)
                if (!cooldown[j] && fabsf(track.boxes[j].d - r.d) < 2.1f)
                    seek(track.boxes[j]);
        if (level > 0)
            for (auto p : track.pads)
                if (fabsf(p.d) < track.half)
                    seek(p);
        for (int j = 0; j < count; j++)
            if (j != i) {
                float ds = track.delta(k[j].s, r.s);
                if (ds > 0 && ds < 9 && fabsf(lane - k[j].d) < 2.05f)
                    lane = k[j].d + (k[j].d < 0 ? 2.7f : -2.7f);
            }
        for (const auto& a : oil)
            if (level && fabsf(track.delta(a.s, r.s) - 10) < 10 && fabsf(lane - a.d) < 2)
                lane = a.d + (a.d < 0 ? 3.f : -3.f);
        r.target = std::clamp(lane, -track.half + 1, track.half - 1);
    }
    // Ciertas IA trazan el ramal, sin desplazarlas de carril de forma instantánea.
    float ds = track.delta(r.s, track.shortcut.center);
    float lane = r.target;
    if (level > 0 && (r.driver + track.id) % 3 == 1 && fabsf(ds) < 50)
        lane = track.shortcut.side * (track.half + 3.1f) * smooth((50 - fabsf(ds)) / 26);
    float steer = std::clamp(.19f * (lane - r.d) - r.yaw * .67f, -1.f, 1.f);
    float pace = .77f + level * .087f + rivalPace[level] + .007f * i + .017f * sinf(timer * .83f + i * 4.37f);
    if (!level)
        pace += easyPace[track.id];
    else
        pace += hardPace[level - 1][track.id];
    pace += std::clamp(gap * .0004f, -.027f, .035f);
    pace -= std::min(.12f, fabsf(cur) * 1.25f) * (1.27f - level * .28f);
    bool drift = level == 2 && fabsf(cur) > .022f && r.speed > 16;
    bool use = r.item != None && r.waiting <= 0;
    if (r.item == Horn && r.waiting > -1.9f) {
        use = false;
        for (int j = level ? 0 : 1; j < count; j++)
            if (j != i && fabsf(track.delta(k[j].s, r.s)) < 10)
                use = true;
    }
    return {steer, pace, false, drift, use};
}
void Race::advance(int i, Drive in, float dt) {
    auto& r = k[i];
    auto& spec = vehicles[r.car];
    auto dec = [&](float& x) { x = std::max(0.f, x - dt); };
    dec(r.boost);
    dec(r.shield);
    dec(r.spin);
    dec(r.safe);
    dec(r.horn);
    dec(r.magnet);
    dec(r.take);
    dec(r.bump);
    dec(r.spray);
    dec(r.kick);
    dec(r.cool);
    r.waiting -= dt;
    if (in.use)
        activate(i);
    auto road = track.get(r.s);
    // La flecha tal como se pulsa, también durante un trompo.
    const float turned = in.turn;
    if (r.spin > 0)
        in = {};
    float slipstream = 0;
    for (int j = 0; j < count; j++)
        if (j != i) {
            float dist = track.delta(k[j].s, r.s);
            if (dist > 1 && dist < (r.magnet > 0 ? 140 : 14) && (r.magnet > 0 || fabsf(r.d - k[j].d) < 1.75f))
                slipstream = r.magnet > 0 ? 10 : 1.75f;
        }
    r.dodge = slipstream;
    const float bend = track.curvature(r.s + 4, 17);
    bool drift = in.drift && r.speed > 10 && !in.brake && fabsf(in.turn) > .08f;
    if (drift) {
        if (!r.slide && !i)
            sound(Sound::Slide, .48f);
        r.slide = true;
        // El turbo se carga girando hacia una curva de verdad, la que se pisa o la que
        // empieza justo delante. Derrapar en recta o a contramano no da impulso.
        float side = std::copysign(1.f, in.turn);
        float curve = std::max(bend * side, track.curvature(r.s + driftAhead, 24) * side);
        float into = sat((curve - driftCurve) / driftCurve);
        // Una flecha que no cuenta como girar tampoco carga el derrape.
        if (r.cool <= 0 && r.pin <= pinLimit && r.flutter <= flutterLimit)
            r.drift = std::min(2.4f, r.drift + dt * into);
    } else {
        if (r.drift >= .46f) {
            const float turbo = r.drift >= 1.35f ? 1.64f : .81f;
            boost(i, turbo);
            r.cool = turbo + driftRest;
        }
        r.drift = 0;
        r.slide = false;
    }
    // Cada punto de velocidad, aceleración o agarre vale un tiempo parecido por carrera.
    float top = 25.3f + (spec.top - 7) * topShare;
    float accel = 9.6f + (spec.acc - 7) * 1.5f;
    float grip = spec.grip * .068f + .54f;
    // El agarre conserva el ritmo al girar y al derrapar.
    float hold = 1 - (spec.grip - 7) * gripShare;
    // Con ayuda al giro, el kart levanta el pie en los virajes si soltamos el volante.
    // Conducir hacia el vértice, escoger un carril y cargar el derrape recupera el ritmo.
    float corner = i || aid < 1 ? 0.f : bend;
    // Dejar una flecha apoyada contra el borde no es conducir: no cuenta hasta soltarla,
    // y mientras tanto la ayuda lleva el kart como si nadie tocara.
    // Tampoco lo es dar toques a ciegas: lo acumulado se olvida despacio.
    const bool pinned = r.pin > pinLimit;
    // Tampoco lo es alternar las flechas sin parar: un par de correcciones no llegan al límite.
    if (i == 0) {
        // Se mira la flecha tal como se pulsa: un trompo no la suelta.
        const int side = turned > .3f ? 1 : turned < -.3f ? -1 : 0;
        // Cuenta cada cambio de lado y cada pulsación nueva, porque aporrear una flecha es lo
        // mismo. No cuenta la pulsación hacia una curva que se pisa o que llega: dirigir a
        // toques también es conducir.
        const bool toward =
            side && (bend * side > .004f || track.curvature(r.s + driftAhead, 24) * side >= .004f);
        if (side && !toward && ((r.side && side != r.side) || !r.held))
            r.flutter = std::min(flutterLimit * 2, r.flutter + 1);
        r.held = side;
        if (side)
            r.side = side;
        r.flutter = std::max(0.f, r.flutter - flutterFade * dt);
    }
    const bool wild = r.flutter > flutterLimit;
    float automatic = pinned || wild ? 1.f : sat(1 - std::copysign(1.f, corner) * in.turn);
    float cut = idleCut * smooth((fabsf(corner) - .009f) * 55) * automatic;
    float maxSpeed = top * in.gas * (1 - cut);
    // El turbo solo tapa el recorte si se gira al menos a medias hacia la curva: un impulso
    // ganado a ciegas y gastado con el volante suelto rinde menos.
    const float spare = cut * sat(automatic * 2 - 1);
    // El aviso de girar cuenta también durante un turbo recortado.
    r.idle = (r.boost > 0 ? spare : cut) > .12f && in.gas > 0 && !in.brake ? r.idle + dt : 0;
    if (r.boost > 0)
        maxSpeed = (top + 10.7f) * (1 - spare);
    // En curva, cada punto de agarre por encima o por debajo de 7 suma o resta velocidad de paso.
    maxSpeed *= 1 + (spec.grip - 7) * gripCorner * smooth((fabsf(bend) - .006f) * 70);
    // Y cada punto de aceleración, empuje al salir de ella.
    r.exit = fabsf(bend) > .009f ? exitTime : std::max(0.f, r.exit - dt);
    if (r.boost <= 0 && fabsf(bend) <= .009f)
        maxSpeed += (spec.acc - 7) * exitShare * sat(r.exit * 2) * in.gas;
    if (r.spin > 0)
        maxSpeed = r.speed * .965f;
    if (r.magnet > 0)
        maxSpeed += 2.9f;
    if (in.gas > 0)
        maxSpeed += slipstream;
    if (in.brake) {
        r.boost = 0;
        maxSpeed = 0;
    }
    const float sn = std::clamp(r.speed / 26.f, 0.f, 1.45f);
    const float rate = dt * (r.boost > 0 ? 26.f : r.magnet > 0 ? 18.f : accel);
    r.speed = approach(r.speed, maxSpeed, r.speed < maxSpeed ? rate : (in.brake ? 27.f : 8.f) * dt);
    r.speed = std::clamp(r.speed - (r.speed > 0 ? dt * road.grade * 6.f : 0.f), 0.f, 42.f);
    r.steer = mix(r.steer, r.stuck ? 0.f : in.turn, follow(11, dt));
    float assist = i ? 1.f : aid == 2 ? .96f : aid == 1 ? .52f : 0.f;
    float curve = road.curve * r.speed;
    float driveAngle = r.steer * (drift ? .78f : .59f) * grip;
    // Con ayuda, el borde se mide donde el kart estará en un instante: derrapando se
    // desplaza de lado demasiado deprisa para frenarlo ya junto al muro.
    const float lead = i || !aid ? 0.f : edgeLead;
    float near = r.d + r.speed * sinf(r.yaw) * lead;
    // El ancho cuenta donde el kart estará, y un poco más allá para ver cerrarse el atajo.
    float limit =
        std::min(track.width(r.s + r.speed * lead, near), track.width(r.s + r.speed * (lead + .4f), near)) -
        1;
    float edge = smooth((fabsf(near) - limit + 2.55f) / 2.9f);
    // Parte del giro de la carretera que la ayuda deja sin seguir.
    float adrift = 1;
    if (i == 0) {
        // Giro a ciegas es pulsar una flecha sin una curva hacia ese lado, ni presente ni a la
        // vista ni recién pasada: en recta de verdad o contra la curva. Quien gira pronto hacia
        // una curva suave, tarde o de más conserva el volante. Lejos del borde sube más
        // despacio, lo que dura de sobra un cambio de carril. Se olvida con la flecha suelta;
        // un trompo anula la entrada sin borrar lo acumulado.
        const int side = turned > .08f ? 1 : turned < -.08f ? -1 : 0;
        if (side != r.anchored)
            r.anchor = 0;
        r.anchored = side;
        const float ahead = track.curvature(r.s + driftAhead, 24);
        // También la curva que asoma más lejos: girar con mucha antelación no es girar a ciegas.
        const float far = track.curvature(r.s + driftAhead + 24, 24);
        if (side && (bend * side > .004f || ahead * side >= .004f || far * side >= .006f))
            r.anchor = pinGrace;
        else
            r.anchor = std::max(0.f, r.anchor - dt);
        const bool loose = aid && side && r.anchor <= 0 && (fabsf(bend) < .003f || bend * side < -.006f);
        if (loose)
            r.pin = std::min(pinLimit + pinHold, r.pin + dt * (edge > .5f && side * near > 0 ? 1.f : .6f));
        else if (!side)
            r.pin = std::max(0.f, r.pin - pinFade * dt);
        else if (r.pin <= pinLimit && bend * side > .006f)
            r.pin = std::max(0.f, r.pin - pinMend * dt);
        // Por encima del límite la flecha no cuenta hasta soltarla, y la ayuda conduce sola.
        r.stuck = side && r.pin > pinLimit;
        // El aviso no parpadea con cada toque: dura un momento tras la última pulsación anulada.
        r.warn = side && (r.stuck || wild)  ? warnTime
                 : r.pin > pinLimit || wild ? std::max(0.f, r.warn - dt)
                                            : 0;
        float center = std::clamp(r.d * .049f, -.25f, .25f);
        driveAngle -= assist * (1 - fabsf(r.steer)) * center;
        if (fabsf(r.d) > track.half - 1 && track.shortcut.bump(track.local(r.s)) > .69f)
            driveAngle += assist * (1 - fabsf(r.steer)) * center;
        // Las dos ayudas sujetan el kart junto al borde; Suave centra menos y gira más lento.
        float guard = aid == 1 ? .9f : assist;
        if (driveAngle * near >= 0)
            driveAngle *= 1 - guard * edge;
        driveAngle -= std::copysign(.28f, near) * edge * guard;
        // Junto al borde, Suave tampoco deja que la curva arrastre el kart contra ese muro.
        if (curve * near < 0)
            adrift = 1 - guard * edge;
        // El separador del atajo es otro muro: la ayuda aparta el kart hacia el lado en que va.
        bool island = false;
        for (float t : {0.f, lead, lead + .4f})
            island = island || track.shortcut.divider(track.local(r.s + r.speed * t));
        if (island && guard > 0) {
            float off = near - track.shortcut.side * track.half;
            float close = smooth((2.7f - fabsf(off)) / 1.5f);
            // Antes de llegar al separador aún se puede elegir lado: manda la flecha.
            // Solo si el kart ya va por ese lado o le da tiempo a cruzar antes de la punta.
            const bool beside = track.shortcut.divider(track.local(r.s));
            const float nose =
                track.delta(track.shortcut.center - track.shortcut.span * .29f, track.local(r.s));
            const bool room = fabsf(off) + 1.1f < .25f * std::max(0.f, nose);
            float away = !beside && fabsf(in.turn) > .3f && (in.turn * off > 0 || room) ? in.turn : off;
            if (driveAngle * away < 0)
                driveAngle *= 1 - guard * close;
            driveAngle += std::copysign(.28f, away) * close * guard;
        }
    }
    float contact = grip * (r.height > .1f ? .54f : 1);
    if (!i && !aid) {
        // Sin asistencia solo el volante modifica el rumbo en coordenadas del mundo.
        // Restamos la rotación del eje local al avanzar por una curva.
        float yawRate = (drift ? 1.96f : 1.68f) * sat(r.speed / 11) * r.steer * contact;
        r.yaw += yawRate * dt;
    } else {
        float steerRate = !i && aid == 1 ? 4.38f : 8.8f;
        float inertia = follow(steerRate * (drift ? .68f : 1.f) * contact, dt);
        r.yaw = mix(r.yaw, driveAngle, inertia) - curve * (1 - assist) * adrift * dt;
    }
    r.yaw = std::clamp(r.yaw, -1.05f, 1.05f);
    r.slip = mix(r.slip, drift ? .42f * r.steer : 0, follow(8, dt));
    r.lean = mix(r.lean, (r.yaw * .72f + curve * .28f) * sn, follow(6, dt));
    r.wheel = wrap(r.wheel + r.speed * dt / .34f);
    float pace = r.speed * (1 - (drift ? .074f : .025f) * hold * fabsf(r.steer));
    float prev = r.s;
    float delta = pace * dt * cosf(r.yaw) / std::clamp(1 - road.curve * r.d, .62f, 1.36f);
    r.s += delta;
    r.d += r.speed * dt * sinf(r.yaw);
    if (!i && !aid)
        r.yaw = std::clamp(r.yaw - wrap(track.get(r.s).yaw - road.yaw), -1.05f, 1.05f);
    float local = track.local(r.s);
    float wall = track.width(r.s, r.d) - .77f;
    auto bump = [&]() {
        if (!r.bump) {
            r.speed *= .65f;
            r.bump = .60f;
            if (i == 0)
                sound(Sound::Hit, .64f);
        }
        r.yaw *= -.34f;
    };
    if (fabsf(r.d) > wall) {
        r.d = std::copysign(wall, r.d);
        // Si un rival acaba de empujarlo hacia ese muro, el kart se apoya en él sin castigo.
        if (r.shoved * r.d > 0)
            r.yaw *= .5f;
        else
            bump();
    }
    r.shoved = approach(r.shoved, 0, dt);
    if (track.shortcut.divider(local) && fabsf(r.d - track.shortcut.side * track.half) < 1.02f) {
        r.d = track.shortcut.side * (track.half + (fabsf(r.d) > track.half ? 1.03f : -1.03f));
        bump();
    }
    // Una rampa incluye aproximación, borde y trayectoria balística. La altura es relativa a la pista.
    if (r.height > 0 || r.up > 0) {
        r.up -= dt * 17.f;
        r.height += dt * r.up;
        r.air += dt;
        if (r.height <= 0) {
            r.height = 0;
            r.up = 0;
            r.kick = .27f;
            if (!i)
                sound(Sound::Land);
            if (r.air > .48f)
                boost(i, .56f);
            r.air = 0;
        }
    }
    if (!r.finish) {
        for (auto f : track.jumps)
            if (fabsf(r.d - f.d) < f.half && local >= f.s && local - f.s < delta) {
                r.height = 1.02f;
                r.up = std::min(7.5f, r.speed * .231f);
                r.air = 0;
                if (!i)
                    sound(Sound::Jump);
            }
        for (auto f : track.pads)
            if (fabsf(r.d - f.d) < f.half && local >= f.s && local - f.s < delta)
                boost(i, 1.34f);
        if (mode != Mode::Clock && !r.item && r.height < 1.52f) {
            for (int j = 0; j < 15; j++)
                if (!cooldown[j] && fabsf(r.d - track.boxes[j].d) < track.boxes[j].half &&
                    fabsf(local - track.boxes[j].s) < 1.36f) {
                    cooldown[j] = 1.72f;
                    r.item = pick(position(i));
                    r.waiting = rng.range(.55f, 1.96f);
                    r.take = .36f;
                    if (!i) {
                        sound(Sound::Pick);
                    }
                    break;
                }
        }
        if (r.s >= track.length * (1 + r.lap)) {
            float time = timer - dt * sat((r.s - track.length * (1 + r.lap)) / std::max(.00001f, r.s - prev));
            if (!i) {
                splits[r.lap] = time - lapTime;
                lapTime = time;
                lapMsg = 1.88f;
                if (r.lap + 1 < laps)
                    sound(Sound::Lap);
            }
            if (++r.lap == laps)
                r.finish = time;
        }
    }
}
void Race::separate() {
    for (int i = 0; i < count; i++)
        for (int j = i + 1; j < count; j++) {
            auto& a = k[i];
            auto& b = k[j];
            if (a.finish || b.finish || fabsf(a.height - b.height) > 1.21f)
                continue;
            float ds = fabsf(track.delta(a.s, b.s)), gap = a.d - b.d;
            if (ds >= 2.77f || fabsf(gap) >= 1.92f)
                continue;
            // Con tope por paso: el solape se deshace en unas décimas y la cámara no da un salto.
            float push = std::copysign(
                std::min(pushStep, (1.92f - fabsf(gap)) * .48f * (1 - smooth((ds - 1.6f) / 1.17f))), gap);
            if (fabsf(push) > .003f) {
                a.shoved = std::copysign(.3f, push);
                b.shoved = -a.shoved;
            }
            a.d = std::clamp(a.d + push, -track.width(a.s, -1) + .77f, track.width(a.s, 1) - .77f);
            b.d = std::clamp(b.d - push, -track.width(b.s, -1) + .77f, track.width(b.s, 1) - .77f);
            if (fabsf(push) > .03f && fabsf(a.speed - b.speed) > 2) {
                float v = (a.speed - b.speed) * .06f;
                a.speed -= v;
                b.speed += v;
            }
        }
}
void Race::recover() {
    auto& r = k[0];
    r.d = r.yaw = r.slip = r.steer = r.spin = r.height = r.up = r.air = r.drift = 0;
    r.speed = std::min(8.f, r.speed);
    r.safe = 1.3f;
}
void Race::tick(float dt, Drive input) {
    if (ended || !(dt > 0))
        return;
    if (start > 0) {
        float was = start;
        start = std::max(0.f, start - dt);
        for (int i = 1; i <= 3; i++)
            if (was > i && start <= i)
                sound(Sound::Ready);
        if (!start)
            sound(Sound::Go);
        return;
    }
    elapsed += dt;
    timer = float(elapsed);
    flash = std::max(0.f, flash - dt);
    lapMsg = std::max(0.f, lapMsg - dt);
    for (auto& t : cooldown)
        t = std::max(0.f, t - dt);
    for (int i = 0; i < count; i++)
        advance(i, i ? bot(i, dt) : input, dt);
    separate();
    weapons(dt);
    if (mode == Mode::Clock && record.data.size() < 18001 && timer >= record.data.size() * Ghost::step)
        record.add(k[0]);
    if (k[0].finish) {
        finishTime = k[0].finish;
        ended = true;
        if (mode == Mode::Clock) {
            record.time = finishTime;
            record.add(k[0]);
        }
        sound(position() == 1 ? Sound::Win : Sound::Done);
    }
}
} // namespace kart
