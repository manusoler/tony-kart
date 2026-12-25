#include "conducir.h"
#include "audio.h"
#include "cadencia.h"
#include <numeric>
#include <set>
#include <zlib.h>

using namespace prueba;

namespace {
void raceMatrix() {
    int tests = 0, jumps = 0, totalItems = 0;
    float minTime = 500, maxTime = 0;
    int positions[3]{};
    for (int id = 0; id < tracks; ++id) {
        Track t;
        t.create(id);
        assert(t.length == routes[id].length && (t.get(0).p - t.get(t.length).p).len() < .001f);
        assert(t.shortcut.center > 80 && t.shortcut.center < t.length - 60);
        for (float s = 0; s < t.length; s += .5f) {
            assert(fabsf(t.delta(s, s + t.length)) < .001f);
            auto v = t.get(s);
            assert(std::isfinite(v.curve) && fabsf(v.grade) < .33f);
            float ds = (t.get(s + .5f).p - v.p).len();
            assert(ds > .45f && ds < .55f);
        }
        // Una misma entrada digital debe permitir tomar todos los ramales con la ayuda de serie.
        Race sc;
        sc.init(id, Mode::Clock, 1, 2, 0, 0, 0);
        sc.start = 0;
        Racer& self = sc.k[0];
        self.speed = 25.3f;
        self.s = t.shortcut.center - 55;
        bool pad = false;
        while (self.s < t.shortcut.center + 60 && sc.timer < 10) {
            float d = self.s - t.shortcut.center;
            bool into = d > -49 && d < -30;
            sc.tick(tick, {into ? t.shortcut.side : 0, 1, false, into});
            if (self.boost > 1.33f && fabsf(self.d) > t.half)
                pad = true;
            assert(!self.bump);
        }
        assert(pad && sc.timer < 4.4f);
        for (int difficulty = 0; difficulty < 3; difficulty++) {
            for (int car = 0; car < cars; car++) {
                int driver = (car + id + difficulty * 3) % 8;
                Race r;
                r.init(id, Mode::Quick, difficulty, 2, driver, car, id % 4, 13567 + 31 * tests);
                assert(r.count == 8 && r.position() == 8);
                std::set<int> grid;
                for (auto& k : r.k)
                    grid.insert(k.driver);
                assert(grid.size() == 8 && *grid.begin() == 0 && *grid.rbegin() == 7);
                int pickups = 0;
                for (int n = 0; n < 210 * 120 && !r.ended; n++) {
                    auto& p = r.k[0];
                    float previous = p.s;
                    r.tick(tick, {0, 1, false, false, true});
                    assert(p.s >= previous && std::isfinite(p.d) && p.speed >= 0 && p.speed <= 42.01f);
                    assert(fabsf(p.d) < t.width(p.s, p.d) && p.height >= 0);
                    for (auto e : r.sounds) {
                        pickups += e.sound == Sound::Pick;
                        jumps += e.sound == Sound::Jump;
                    }
                    r.sounds.clear();
                }
                assert(r.ended && r.k[0].lap == 3 && r.finishTime > 85 && r.finishTime < 190);
                auto order = r.order();
                for (int n = 0; n < 8; n++) {
                    assert(r.position(order[n]) == n + 1);
                    assert(r.k[n].s > t.length && std::isfinite(r.k[n].speed));
                }
                float time = r.timer;
                r.tick(tick, {0, 1});
                assert(r.ended && r.timer == time && r.position() >= 1 && r.position() <= pilots);
                assert(fabsf(r.splits[0] + r.splits[1] + r.splits[2] - r.finishTime) < .01f);
                totalItems += pickups;
                positions[difficulty] += r.position();
                minTime = std::min(minTime, r.finishTime);
                maxTime = std::max(maxTime, r.finishTime);
                tests++;
            }
        }
    }
    assert(jumps >= 144 && totalItems >= 144 && tests == 144);
    assert(positions[0] < positions[1] && positions[1] < positions[2]);
    printf("%d carreras de tres vueltas, %.1f a %.1f s. %d saltos y %d objetos. Puestos medios %.2f / %.2f / "
           "%.2f\n",
           tests, minTime, maxTime, jumps, totalItems, positions[0] / 48.f, positions[1] / 48.f,
           positions[2] / 48.f);
}

// Las tres barras del garaje pesan en la carrera y ningún coche domina a los demás.
void carBalance() {
    auto lap = [](int car, int id, int aid) {
        Race r;
        r.init(id, Mode::Clock, 1, aid, 0, car, 0);
        while (!r.ended && r.timer < 200)
            r.tick(tick, {0, 1});
        assert(r.ended);
        return r.finishTime;
    };
    float sum[cars]{}, low = 1e9f, high = 0;
    for (int car = 0; car < cars; car++) {
        for (int id = 0; id < tracks; id++)
            sum[car] += lap(car, id, 2) / tracks;
        low = std::min(low, sum[car]);
        high = std::max(high, sum[car]);
    }
    // Sin tocar la pantalla solo cuentan la velocidad y el agarre. Es el caso más desigual.
    assert(high - low < 7.5f);
    // Conduciendo, girando hacia cada curva, los seis quedan dentro del 1 % y ninguno es el más
    // rápido ni el más lento en los ocho circuitos: la aceleración cuenta al salir de las curvas.
    {
        float total[cars]{}, each[cars][tracks];
        int first[cars]{}, last[cars]{};
        for (int car = 0; car < cars; car++)
            for (int id = 0; id < tracks; id++) {
                Race r;
                r.init(id, Mode::Clock, 1, 2, 0, car, 0);
                while (!r.ended && r.timer < 200) {
                    float c = r.track.curvature(r.k[0].s + 4, 17);
                    r.tick(tick, {fabsf(c) > .006f ? std::copysign(1.f, c) : 0.f, 1});
                }
                assert(r.ended);
                total[car] += each[car][id] = r.finishTime;
            }
        for (int id = 0; id < tracks; id++) {
            int quick = 0, slow = 0;
            for (int car = 1; car < cars; car++) {
                if (each[car][id] < each[quick][id])
                    quick = car;
                if (each[car][id] > each[slow][id])
                    slow = car;
            }
            first[quick]++, last[slow]++;
        }
        float quick = *std::min_element(total, total + cars), slow = *std::max_element(total, total + cars);
        printf("Conduciendo, los seis coches suman de %.1f a %.1f s en ocho contrarrelojes (%.2f %%).\n",
               quick, slow, 100 * (slow - quick) / quick);
        assert(slow - quick < quick * .01f);
        for (int car = 0; car < cars; car++)
            assert(first[car] < tracks && last[car] < tracks);
    }
    // Velocidad: el Fórmula corre más en recta que el Todoterreno.
    auto straight = [](int car) {
        Race r;
        r.init(0, Mode::Clock, 1, 2, 0, car, 0);
        float best = 0;
        for (int n = 0; n < 120 * 16; n++) {
            r.tick(tick, {0, 1});
            if (fabsf(r.track.curvature(r.k[0].s + 4, 17)) < .004f && !r.k[0].boost)
                best = std::max(best, r.k[0].speed);
        }
        return best;
    };
    assert(straight(2) > straight(0) + .5f && straight(0) > straight(3) + .3f);
    // Aceleración: el Buggy saca más partido al mismo impulso que la Lancha.
    auto turbo = [](int car) {
        Race r;
        r.init(0, Mode::Clock, 1, 2, 0, car, 0);
        r.boost(0, 1);
        return r.k[0].boost;
    };
    assert(turbo(1) > turbo(0) && turbo(0) > turbo(5));
    // Agarre: el Todoterreno pasa por curva más deprisa que el Retro, que corre más en recta.
    auto bend = [](int car) {
        Race r;
        r.init(4, Mode::Clock, 1, 2, 0, car, 0);
        float sum = 0;
        int n = 0;
        while (!r.ended && r.timer < 200) {
            r.tick(tick, {0, 1});
            if (fabsf(r.track.curvature(r.k[0].s + 4, 17)) > .03f && !r.k[0].boost && !r.k[0].bump) {
                sum += r.k[0].speed;
                n++;
            }
        }
        assert(n > 500);
        return sum / n;
    };
    assert(bend(3) > bend(4));
    printf("Seis coches con %.1f s de diferencia máxima sin tocar la pantalla. Velocidad, aceleración y "
           "agarre con efecto propio.\n",
           high - low);
}
void manualSteering() {
    // Un pulso de 125 ms por decisión, con los mismos valores digitales de las flechas.
    for (int id = 0; id < tracks; id++) {
        Race r;
        r.init(id, Mode::Clock, 0, 0, 0, 0, 0);
        auto& self = r.k[0];
        auto& t = r.track;
        for (int frame = 0; frame < 192 * 8 && !r.ended; frame++) {
            float target = std::clamp(-self.d * .071f + t.curvature(self.s, 10) * 3.2f, -.41f, .41f);
            float error = target - self.yaw - self.steer * .183f;
            float turn = fabsf(error) > .135f && self.speed > 9 ? std::copysign(1.f, error) : 0;
            for (int j = 0; j < 15; j++) {
                r.tick(tick, {turn, 1});
                assert(!self.bump);
            }
        }
        assert(r.ended && r.timer < 160);
        // El volante desconectado en este modo no debe trazar por sí mismo la primera curva.
        r.init(id, Mode::Clock, 0, 0, 0, 0, 0);
        for (int j = 0; j < 30 * 120 && !self.bump; j++)
            r.tick(tick, {0, 1});
        assert(self.bump);
    }
    // La pintura no debe cambiar la física. Dos colores, un único tiempo.
    Race a, b;
    a.init(6, Mode::Clock, 0, 1, 6, 3, 0);
    b.init(6, Mode::Clock, 0, 1, 6, 3, 6);
    while (!a.ended && a.timer < 180) {
        a.tick(tick, {0, 1});
        b.tick(tick, {0, 1});
        assert(a.k[0].s == b.k[0].s && a.k[0].speed == b.k[0].speed);
    }
    assert(a.ended && b.ended && a.finishTime == b.finishTime);
    puts("Volante sin asistencia en ocho pistas y prestaciones idénticas con las pinturas.");
}

void itemRules() {
    Race r;
    r.init(0, Mode::Quick, 1, 2, 2, 4, 0);
    r.start = 0;
    auto& p = r.k[0];
    auto& other = r.k[1];
    p.s = 0;
    p.speed = 23;
    other.s = 6;
    other.d = p.d;
    for (int i = 2; i < pilots; i++)
        r.k[i].s = 320 + 15 * i;
    p.item = Boost;
    r.activate(0);
    assert(!p.item && p.boost > 2);
    p.item = Shield;
    r.activate(0);
    r.impact(0);
    assert(!p.spin && !p.shield && p.safe);
    p.safe = 0;
    r.impact(0);
    assert(p.spin > 0 && !p.boost && p.safe > 2);
    float v = p.speed;
    r.impact(0);
    assert(p.speed == v);
    // Recolocar no ahorra el trompo que quede ni la protección que lo acompaña.
    const float spin = p.spin, safe = p.safe;
    r.recover();
    assert(p.safe == safe && p.spin == spin && !p.d && p.speed <= 8.f);
    // Protege al que está casi parado; no sirve de escudo a quien va lanzado o tiene un tomate detrás.
    p.spin = p.safe = 0;
    p.speed = 4;
    p.boost = 1;
    r.recover();
    assert(p.safe > 1 && !p.boost);
    p.safe = 0;
    p.speed = 25;
    r.recover();
    assert(!p.safe && p.speed <= 8);
    p.speed = 4;
    r.alert = 1;
    r.recover();
    assert(!p.safe);
    r.alert = 0;
    p.spin = 0;
    p.item = Tomato;
    other.d = 0;
    r.activate(0);
    assert(r.shots.size() == 1 && r.shots[0].to == 1);
    for (int i = 0; i < 20; i++)
        r.tick(tick, {0, 1});
    assert(other.spin > 0 && r.shots.empty());
    p.item = Oil;
    r.activate(0);
    assert(r.oil.size() == 1);
    other.s = r.oil[0].s;
    other.d = p.d;
    other.spin = other.safe = 0;
    r.tick(tick, {0, 1});
    assert(other.spin > 0 && r.oil.empty());
    p.item = Magnet;
    r.activate(0);
    other.s = p.s + 45;
    r.tick(tick, {0, 1});
    assert(p.magnet > 0 && p.dodge == 10);
    p.item = Horn;
    other.s = p.s - 8;
    other.spin = other.safe = 0;
    r.shots.push_back({p.s - 9, p.d, 1, 1, 0});
    r.activate(0);
    assert(p.horn > 0 && other.spin > 0 && !r.shots[0].life);
    // Un rival que ya ha cruzado la meta no detiene el tomate dirigido al siguiente.
    Race late;
    late.init(0, Mode::Quick, 1, 2, 2, 4, 0);
    late.start = 0;
    for (int i = 1; i < pilots; i++) {
        late.k[i].s = 400 + 15 * i;
        late.k[i].d = 0;
    }
    late.k[0].s = 100;
    late.k[0].d = 0;
    late.k[1].s = 110;
    late.k[1].finish = 1;
    late.k[2].s = 130;
    late.k[0].item = Tomato;
    late.activate(0);
    assert(late.shots.size() == 1 && late.shots[0].to == 2);
    for (int i = 0; i < 300 && !late.shots.empty(); i++)
        late.tick(tick, {0, 1});
    assert(late.shots.empty() && late.k[2].spin > 0 && !late.k[1].spin);
    // Un rival no suelta el aceite delante de quien lo sigue de cerca, pero tampoco lo guarda siempre.
    for (float gap : {8.f, 15.f, 40.f}) {
        Race drop;
        drop.init(0, Mode::Quick, 1, 2, 0, 0, 0, 3);
        drop.start = 0;
        for (int i = 1; i < pilots; i++)
            drop.k[i].s = 300 + 15 * i;
        float held = 0;
        drop.k[1].item = Oil;
        drop.k[1].waiting = 0;
        while (drop.oil.empty() && held < 9) {
            drop.k[0].s = 100;
            drop.k[1].s = 100 + gap;
            drop.k[0].d = drop.k[1].d = 0;
            drop.tick(tick, {0, 1});
            // Los demás también cogen cajas: aquí solo cuenta el objeto del que va delante.
            for (int i = 2; i < pilots; i++)
                drop.k[i].item = None;
            held += tick;
        }
        assert(gap < oilClose ? held >= 9 : gap < oilRoom ? fabsf(held - oilWait) < .1f : held < .1f);
    }
    // Al kart que va casi al lado lo adelantaría sin tocarlo: apunta al siguiente. Si va justo
    // delante y en el mismo carril, a ese.
    for (float lane : {3.f, 0.f}) {
        Race tight;
        tight.init(0, Mode::Quick, 1, 2, 0, 0, 0);
        tight.start = 0;
        for (int i = 1; i < pilots; i++)
            tight.k[i].s = 500 + 15 * i;
        tight.k[0].s = 100;
        tight.k[0].d = 0;
        tight.k[1].s = 103;
        tight.k[1].d = lane;
        tight.k[2].s = 116;
        tight.k[2].d = 0;
        tight.k[0].item = Tomato;
        tight.activate(0);
        assert(tight.shots.size() == 1 && tight.shots[0].to == (lane > 0 ? 2 : 1));
    }
    // La bocina se anuncia solo cuando el tomate ya está a su alcance, y entonces lo revienta.
    for (float gap : {24.f, 16.f, 11.f}) {
        Race horn;
        horn.init(0, Mode::Quick, 1, 2, 0, 0, 0);
        horn.start = 0;
        for (int i = 1; i < pilots; i++)
            horn.k[i].s = 500 + 15 * i;
        horn.k[0].s = 200;
        horn.k[0].d = 0;
        horn.k[0].item = Horn;
        horn.shots.push_back({200 - gap, 0, 2, 3, 0});
        horn.tick(tick, {0, 1});
        assert(horn.alert > 0 && horn.incoming == (gap < hornGuard));
        horn.activate(0);
        assert((horn.shots[0].life <= 0) == horn.incoming);
    }
    // La bocina de un rival se anuncia, alcanza menos que la del jugador y un golpe la corta.
    for (int skill : {0, 1, 2})
        for (float gap : {5.f, 10.f})
            for (bool stop : {false, true}) {
                Race rival;
                rival.init(0, Mode::Quick, skill, 2, 0, 0, 0);
                rival.start = 0;
                for (int i = 2; i < pilots; i++)
                    rival.k[i].s = 500 + 15 * i;
                rival.k[0].s = 200;
                rival.k[1].s = 200 + gap;
                rival.k[0].d = rival.k[1].d = 0;
                rival.k[1].item = Horn;
                rival.activate(1);
                assert(!rival.k[0].spin && (rival.k[1].charge > 0) == (skill > 0));
                if (!skill)
                    continue;
                int beeps = 0;
                float wait = 0;
                for (; wait < 1 && rival.k[1].item; wait += tick) {
                    // Los dos quietos: el hueco no cambia mientras dura el aviso.
                    rival.k[0].speed = rival.k[1].speed = 0;
                    rival.sounds.clear();
                    rival.tick(tick, {});
                    for (auto e : rival.sounds)
                        beeps += e.sound == Sound::Warn;
                    if (stop) {
                        rival.impact(1);
                        assert(!rival.k[1].charge);
                        break;
                    }
                }
                assert(beeps == 1);
                if (stop)
                    continue;
                assert(fabsf(wait - hornDelay) < .03f && !rival.honk);
                assert((rival.k[0].spin > 0) == (gap < rivalHorn));
            }
    // Tres karts en el mismo sitio se separan en décimas, sin saltos.
    for (float d : {-2.f, 0.f, 2.f}) {
        Race pile;
        pile.init(0, Mode::Quick, 1, 2, 0, 0, 0);
        pile.start = 0;
        for (int i = 0; i < pilots; i++) {
            pile.k[i].s = i < 3 ? 200 + .2f * i : 500 + 15 * i;
            pile.k[i].d = i < 3 ? d + .1f * i : 0;
            pile.k[i].speed = 20;
        }
        for (int j = 0; j < 72; j++) {
            float was = pile.k[0].d;
            pile.tick(tick, {0, 1});
            assert(fabsf(pile.k[0].d - was) < .2f);
        }
        for (int i = 0; i < 3; i++)
            for (int j = i + 1; j < 3; j++)
                assert(fabsf(pile.track.delta(pile.k[i].s, pile.k[j].s)) > 1.6f ||
                       fabsf(pile.k[i].d - pile.k[j].d) > 1.2f);
    }
    // Cambiar de flecha sin levantar el dedo devuelve el volante a quien ya conduce, y una
    // pulsación nueva hacia la curva que se pisa, a quien se apoyó en la salida.
    for (int sides : {0, 3}) {
        Race r;
        r.init(0, Mode::Clock, 0, 2, 0, 0, 0, 1);
        r.start = 0;
        auto& p = r.k[0];
        while (fabsf(r.track.curvature(p.s + 4, 17)) < .012f)
            r.tick(tick, {0, 1});
        const float turn = std::copysign(1.f, r.track.curvature(p.s + 4, 17));
        p.sides = sides;
        p.pin = pinLimit + pinHold;
        p.anchored = -int(turn);
        r.tick(tick, {-turn, 1});
        assert(p.stuck);
        r.tick(tick, {turn, 1});
        assert(!p.stuck && p.pin <= pinLimit);
    }
    // En la salida, colocarse a toques entre los karts no cuenta como dirigir a ciegas.
    {
        Race grid;
        grid.init(0, Mode::Quick, 0, 2, 0, 0, 0);
        grid.start = 0;
        for (int j = 0; !grid.k[0].sides && grid.k[0].missed <= 0 && j < 1200; j++) {
            const int phase = j % 48;
            grid.tick(tick, {phase < 24 ? (j / 48 % 2 ? 1.f : -1.f) : 0.f, 1});
            assert(grid.k[0].flutter == 0);
        }
        assert(grid.k[0].s > 40);
    }
    // Un rival se guarda el tomate mientras tiene al jugador pegado delante, con un tope.
    {
        Race near;
        near.init(0, Mode::Quick, 1, 0, 0, 0, 0);
        near.start = 0;
        for (int i = 2; i < pilots; i++)
            near.k[i].s = 500 + 15 * i;
        float lead = 16;
        auto hold = [&] {
            near.k[0].s = 200 + lead;
            near.k[1].s = 200;
            near.k[1].item = Tomato;
            // Los demás también cogen cajas: aquí no cuentan.
            for (int i = 2; i < pilots; i++)
                near.k[i].item = None;
        };
        hold();
        near.k[1].waiting = 0;
        near.shots.clear();
        for (float t = 0; t < tomatoWait - 1; t += tick, hold())
            near.tick(tick, {0, 1});
        assert(near.shots.empty());
        // Pegado al jugador no lo lanza ni al agotar la espera.
        lead = 8;
        hold();
        for (int j = 0; j < 480; j++, hold())
            near.tick(tick, {0, 1});
        assert(near.shots.empty());
        lead = 16;
        hold();
        for (int j = 0; near.shots.empty() && j < 240; j++, hold())
            near.tick(tick, {0, 1});
        assert(!near.shots.empty());
    }
    // Dos karts que se giran uno contra otro chocan y no se atraviesan.
    {
        Race pair;
        pair.init(0, Mode::Quick, 1, 0, 0, 0, 0);
        pair.start = 0;
        for (int i = 2; i < pilots; i++)
            pair.k[i].s = 500 + 15 * i;
        pair.k[0].s = pair.k[1].s = 200;
        pair.k[0].d = -1.5f;
        pair.k[1].d = 1.5f;
        pair.k[0].speed = pair.k[1].speed = 28;
        pair.k[0].yaw = .35f;
        pair.k[1].yaw = -.35f;
        // Sea cual sea el signo del giro, se prueba el que los acerca.
        Race probe = pair;
        probe.tick(tick, {0, 1});
        if (probe.k[0].d < pair.k[0].d)
            std::swap(pair.k[0].yaw, pair.k[1].yaw);
        float deep = 0;
        for (int j = 0; j < 120; j++) {
            pair.tick(tick, {0, 1});
            if (fabsf(pair.track.delta(pair.k[0].s, pair.k[1].s)) < 1.7f &&
                fabsf(pair.k[0].d - pair.k[1].d) < 1)
                deep += tick;
        }
        assert(deep < .2f);
    }
    // Las diferencias de tiempo cuadran con los dos tiempos que se ven.
    assert(hundredths(146.1249f) == 14612 && clockString(146.1249f) == "2:26.12");
    // Un tomate dirigido a otro piloto avisa al jugador si viene por su carril.
    for (float lane : {0.f, 4.f}) {
        Race near;
        near.init(0, Mode::Quick, 1, 2, 0, 0, 0);
        near.start = 0;
        for (int i = 1; i < pilots; i++) {
            near.k[i].s = 500 + 15 * i;
            near.k[i].d = lane;
        }
        near.k[0].s = 200;
        near.k[0].d = 0;
        near.k[3].s = 150;
        near.shots.push_back({185, lane, 1, 3, 2});
        near.tick(tick, {0, 1});
        assert((near.alert > 0) == (lane == 0));
        int beeps = 0;
        for (int n = 0; n < 5; n++) {
            for (auto e : near.sounds)
                beeps += e.sound == Sound::Warn;
            near.sounds.clear();
            near.tick(tick, {0, 1});
        }
        // El pitido suena una sola vez al aparecer el aviso.
        assert(beeps == (lane == 0));
    }
    int catchup[2]{};
    for (int i = 0; i < 2; ++i)
        for (int j = 0; j < 8000; ++j) {
            auto item = r.pick(i ? 8 : 1);
            catchup[i] += (item == Magnet || item == Boost);
        }
    assert(catchup[1] > 2 * catchup[0]);
    // Sin nadie al alcance por delante, las cajas no dan tomates ni imanes.
    {
        Race lone;
        lone.init(0, Mode::Quick, 1, 2, 0, 0, 0, 5);
        for (int i = 0; i < lone.count; i++)
            lone.k[i].s = i ? 600 + 5 * i : 300;
        int seen[8]{}, close[8]{};
        for (int j = 0; j < 4000; j++)
            seen[lone.supply(0)]++;
        assert(!seen[Tomato] && !seen[Magnet] && seen[Boost]);
        lone.k[1].s = 400;
        for (int j = 0; j < 4000; j++)
            close[lone.supply(0)]++;
        assert(close[Tomato] && close[Magnet]);
        lone.k[0].s = 700;
        std::fill(std::begin(seen), std::end(seen), 0);
        for (int j = 0; j < 4000; j++)
            seen[lone.supply(0)]++;
        assert(lone.position() == 1 && !seen[Tomato] && !seen[Magnet] && seen[Shield] && seen[Oil]);
    }
    puts("Seis objetos, reparto por puesto, defensa, invulnerabilidad y recolocación comprobados.");
}

// El avance que se dibuja debe ser uniforme aunque la pantalla no vaya a un múltiplo de 120 Hz.
void smoothDrawing() {
    for (float hz : {60.f, 90.f, 144.f}) {
        Game g;
        g.init();
        g.profile.tutorial = false;
        g.begin(false);
        assert(g.shown(0).s == g.race.k[0].s);
        // Sin nadie alrededor: el contacto con otro kart sí cambia el avance.
        for (int i = 1; i < pilots; i++)
            g.race.k[i].s += 300;
        Random noise;
        float worst = 0;
        for (int f = 0; f < int(hz * 9); f++) {
            float dt = 1 / hz + noise.range(-.0005f, .0005f);
            float before = g.shown(0).s, speed = g.race.k[0].speed;
            g.step(dt);
            if (f > hz * 7 && g.page == Page::Running) {
                assert(speed > 15);
                worst = std::max(worst, fabsf((g.shown(0).s - before) / (speed * dt) - 1));
            }
        }
        assert(g.between >= 0 && g.between <= 1 && worst < .05f);
    }
    puts("Avance dibujado uniforme a 60, 90 y 144 Hz con fluctuación de reloj.");
}
void checkButtons(const Game& g) {
    auto& screen = g.screen;
    assert(!g.buttons.empty());
    for (auto& b : g.buttons) {
        if (b.pos.x - b.half.x < screen.L - .05f || b.pos.x + b.half.x > screen.R + .05f ||
            b.pos.z - b.half.z < screen.T - .05f || b.pos.z + b.half.z > screen.B + .05f) {
            fprintf(stderr, "Botón %d fuera de zona segura, pantalla %d, %d x %d\n", int(b.act), int(g.page),
                    screen.width, screen.height);
            abort();
        }
        for (const auto& hit : g.buttons) {
            if (hit.act == b.act && hit.value == b.value)
                continue;
            assert(!hit.contains(b.pos));
        }
    }
    for (auto point : g.ui.points)
        assert(std::isfinite(point.x) && std::isfinite(point.y));
}
// Con el descarte de caras traseras, todas las caras de un volumen cerrado miran hacia
// fuera, también con la pose reflejada, y las piezas planas se ven por los dos lados.
void solids() {
    auto outward = [](const Mesh& m, V3 inside) {
        for (size_t t = 0; t + 2 < m.indices.size(); t += 3) {
            V3 a = m.vertices[m.indices[t]].p, b = m.vertices[m.indices[t + 1]].p,
               c = m.vertices[m.indices[t + 2]].p;
            V3 n = cross(b - a, c - a);
            if (dot(n, n) > 1e-10f && dot(n, (a + b + c) * (1.f / 3) - inside) < 0)
                return false;
        }
        return !m.indices.empty();
    };
    Pose poses[] = {Pose{{3, 1, -2}}, Pose{{3, 1, -2}}.yaw(1.1f).pitch(.4f).scaled(1.7f),
                    Pose{{3, 1, -2}, X * -1.f, Y, Z}, Pose{{3, 1, -2}, X, Y * -1.f, Z}.roll(.7f)};
    for (const Pose& pose : poses)
        for (bool reduced : {false, true}) {
            auto fresh = [&] {
                Mesh m;
                m.pose = pose;
                m.reduced = reduced;
                return m;
            };
            Mesh m = fresh();
            m.box({1, 2, 3}, {2, 1, 3}, 0xffffff);
            assert(outward(m, pose({1, 2, 3})) && m.indices.size() == 36);
            m = fresh();
            m.box({1, 2, 3}, {-2, 1, 3}, 0xffffff, Mate, .8f, false);
            assert(outward(m, pose({1, 2, 3})));
            m = fresh();
            m.rod({0, 0, 0}, {1, 3, 1}, .5f, .3f, 0xffffff, 9);
            assert(outward(m, pose({.5f, 1.5f, .5f})));
            m = fresh();
            m.rod({0, 3, 0}, {0, 0, 0}, .5f, 0, 0xffffff);
            assert(outward(m, pose({0, 1.5f, 0})));
            m = fresh();
            m.cylinder({1, 1, 1}, .7f, 2, 0xffffff);
            assert(outward(m, pose({1, 1, 1})));
            m = fresh();
            m.ball({1, 1, 1}, {.7f, 1.2f, .5f}, 0xffffff);
            assert(outward(m, pose({1, 1, 1})));
            m = fresh();
            m.roundBox({1, 1, 1}, {2, 1, 3}, .3f, 0xffffff);
            assert(outward(m, pose({1, 1, 1})));
            // Las piezas planas y las barras sin tapas se emiten por las dos caras.
            m = fresh();
            m.tri({0, 0, 0}, {1, 0, 0}, {0, 1, 0}, 0xffffff);
            m.ground({0, 0, 0}, 2, 2, 0xffffff);
            m.rod({0, 0, 0}, {0, 2, 0}, .5f, .5f, 0xffffff, 8, Mate, false);
            // Una barra gruesa conserva sus ocho lados en el modelo simple; una fina baja a seis.
            assert(m.indices.size() == size_t(6 + 12 + 8 * 12) && !m.solid);
            m = fresh();
            m.rod({0, 0, 0}, {0, 2, 0}, .1f, .1f, 0xffffff, 8, Mate, false);
            assert(m.indices.size() == size_t((reduced ? 6 : 8) * 12));
            // A lo lejos se omiten las piezas pequeñas, y el umbral cero no quita ninguna.
            m = fresh();
            m.tiny = reduced ? .3f : 0;
            m.box({0, 0, 0}, {.1f, .1f, .1f}, 0xffffff);
            m.ball({0, 0, 0}, {.05f, .05f, .05f}, 0xffffff);
            assert(m.indices.empty() == reduced);
        }
    // Los giros guardados dan los mismos puntos que la fórmula de la esfera, con cualquier detalle.
    for (int n : {3, 8, 36, Circles::most, 60})
        for (int rings : {2, 5, 24}) {
            Mesh m;
            const V3 at{1, 2, 3}, r{.7f, 1.2f, .5f};
            m.ball(at, r, 0xffffff, n, rings);
            const int sides = std::min(n, Circles::most);
            assert(m.indices.size() == size_t(sides * (rings - 1) * 2 * 3));
            for (const auto& v : m.vertices) {
                const V3 q = v.p - at;
                assert(fabsf(sq(q.x / r.x) + sq(q.y / r.y) + sq(q.z / r.z) - 1) < 1e-4f);
            }
        }
    puts("Volúmenes cerrados con todas las caras hacia fuera en cuatro poses y dos niveles de detalle.");
}
// La dificultad es una escalera: los rivales corren más en cada nivel y en cada pista,
// y quien no gira no gana en Paseo ni en Sport con ninguna ayuda.
void ladder() {
    float mean[3] = {};
    for (int id = 0; id < tracks; id++) {
        float best[3] = {};
        for (int level = 0; level < 3; level++) {
            // Con pocas semillas, la suerte de los objetos pesa más que un peldaño.
            for (uint32_t seed = 1; seed <= 12; seed++) {
                Race r;
                r.init(id, Mode::Quick, level, 2, 0, 0, 0, seed * 7919);
                float first = 0;
                while (!first && r.timer < 260) {
                    r.tick(tick, {0, 0});
                    for (int i = 1; i < 8; i++)
                        if (r.k[i].finish > 0 && !first)
                            first = r.timer;
                }
                assert(first > 0);
                best[level] += first / 12;
            }
            mean[level] += best[level] / tracks;
        }
        assert(best[1] < best[0] && best[2] < best[1]);
    }
    assert(mean[0] - mean[1] > 5 && mean[1] - mean[2] > 5);
    // Sin girar no se gana, tampoco tocando el objeto en cuanto llega.
    int wins[2][2] = {}, races = 0;
    for (int level = 0; level < 2; level++)
        for (int use = 0; use < 2; use++)
            for (int aid = 1; aid <= 2; aid++)
                for (int id = 0; id < tracks; id++)
                    for (uint32_t seed = 1; seed <= 3; seed++) {
                        Race r;
                        r.init(id, Mode::Quick, level, aid, int(seed + id) % 8, int(seed + id) % cars, 0,
                               seed * 104729 + id);
                        float wait = 0;
                        while (!r.ended && r.timer < 260) {
                            const auto& p = r.k[0];
                            wait = use && p.item && !p.take && !p.spin ? wait + tick : 0;
                            const bool tap = wait > .8f;
                            if (tap)
                                wait = 0;
                            r.tick(tick, {0, 1, false, false, tap});
                        }
                        wins[level][use] += r.position() == 1;
                        races += !level && !use;
                    }
    // Dejar una flecha pulsada toda la carrera tampoco gana: apoyada contra el borde no cuenta.
    int held[2] = {}, heldRaces = 0;
    for (int turn : {-1, 1})
        for (int id = 0; id < tracks; id++)
            for (uint32_t seed = 1; seed <= 3; seed++) {
                Race r;
                r.init(id, Mode::Quick, 0, 2, int(seed + id) % 8, int(seed + id) % cars, 0,
                       seed * 104729 + id);
                float wait = 0;
                while (!r.ended && r.timer < 260) {
                    const auto& p = r.k[0];
                    wait = p.item && !p.take && !p.spin ? wait + tick : 0;
                    const bool tap = wait > .8f;
                    if (tap)
                        wait = 0;
                    r.tick(tick, {float(turn), 1, false, false, tap});
                }
                held[turn > 0] += r.position() == 1;
                heldRaces += turn < 0;
            }
    // Alternar las flechas a ciegas tampoco gana, y un par de correcciones seguidas no cuenta como eso.
    int wild = 0;
    for (int aid = 1; aid <= 2; aid++)
        for (int id = 0; id < tracks; id++)
            for (uint32_t seed = 1; seed <= 3; seed++) {
                Race r;
                r.init(id, Mode::Quick, 0, aid, int(seed + id) % 8, int(seed + id) % cars, 0,
                       seed * 104729 + id);
                float wait = 0;
                while (!r.ended && r.timer < 260) {
                    const auto& p = r.k[0];
                    wait = p.item && !p.take && !p.spin ? wait + tick : 0;
                    const bool tap = wait > .8f;
                    if (tap)
                        wait = 0;
                    r.tick(tick, {fmodf(r.timer, .5f) < .25f ? -1.f : 1.f, 1, false, false, tap});
                }
                wild += r.position() == 1;
            }
    printf("Alternando las flechas a ciegas en Paseo: %d victorias de 48.\n", wild);
    assert(wild <= 5);
    {
        Race r;
        r.init(0, Mode::Clock, 0, 2, 0, 0, 0, 1);
        r.start = 0;
        // Con la primera curva ya hecha: antes no cuenta.
        r.k[0].sides = 1;
        for (int n = 0; n < 120; n++)
            r.tick(tick, {n < 40 ? 1.f : n < 80 ? -1.f : 1.f, 1});
        assert(r.k[0].flutter > .5f && r.k[0].flutter < flutterLimit);
    }
    printf("Flecha mantenida en Paseo: %d y %d victorias de %d.\n", held[0], held[1], heldRaces);
    assert(held[0] * 5 <= heldRaces && held[1] * 5 <= heldRaces);
    // Girar pronto hacia cada curva, también las suaves, no pierde el volante en ningún circuito.
    for (int aid = 1; aid <= 2; aid++)
        for (int id = 0; id < tracks; id++) {
            Race r;
            r.init(id, Mode::Clock, 0, aid, 0, 0, 0, 1);
            r.start = 0;
            const auto& p = r.k[0];
            while (p.lap < 1 && r.timer < 120) {
                float c = r.track.curvature(p.s + 4, 17);
                r.tick(tick, {fabsf(c) > .004f ? std::copysign(1.f, c) : 0.f, 1});
                assert(p.pin <= pinLimit);
            }
            assert(p.lap == 1);
        }
    // En la salida, moverse entre los karts es colocarse: ni anula la flecha ni riñe.
    for (int aid : {1, 2})
        for (int id = 0; id < tracks; id++)
            for (float first : {-1.f, 1.f}) {
                Race r;
                r.init(id, Mode::Quick, 0, aid, 0, 0, 0, 1);
                r.start = 0;
                const auto& p = r.k[0];
                const float d = p.d;
                float moved = 0;
                while (r.timer < 3.2f && !p.missed && !p.sides) {
                    const float t = r.timer - .8f;
                    const float turn = t < 0       ? 0
                                       : t < .85f  ? first
                                       : t < 1.2f  ? 0
                                       : t < 1.8f  ? -first
                                       : t < 2.05f ? 0
                                                   : first;
                    r.tick(tick, {turn, 1});
                    assert(p.pin <= pinLimit && p.warn <= 0);
                    moved = std::max(moved, fabsf(p.d - d));
                }
                // La flecha movía el kart de verdad.
                assert(moved > .4f || p.sides || p.missed > 0);
            }
    // Sin ayuda la flecha siempre gira: aporrearla no pide soltarla.
    {
        Race r;
        r.init(0, Mode::Quick, 0, 0, 0, 0, 0, 1);
        r.start = 0;
        for (int n = 0; n < 120 * 12; n++) {
            r.tick(tick, {n / 15 % 2 ? 1.f : -1.f, 1});
            assert(r.k[0].warn <= 0 && !r.k[0].stuck);
        }
    }
    // El aviso de soltar la flecha no parpadea al aporrearla: dura entre toque y toque.
    // Se aporrea al lado contrario de la primera curva: en la salida aún no cuenta.
    {
        Race r;
        r.init(0, Mode::Clock, 0, 2, 0, 0, 0, 1);
        int n = 0;
        auto tap = [&] { r.tick(tick, {n++ % 20 < 10 ? 1.f : 0.f, 1}); };
        while (r.k[0].warn <= 0 && r.timer < 40)
            tap();
        assert(r.k[0].warn > 0);
        for (int k = 0; k < 120 * 2; k++) {
            tap();
            assert(r.k[0].warn > 0);
        }
        // Con la flecha suelta se retira enseguida.
        for (int k = 0; k < 120; k++)
            r.tick(tick, {0, 1});
        assert(r.k[0].warn <= 0);
    }
    // Un turbo gastado sin girar en una curva también cuenta para el aviso de girar.
    {
        Race r;
        r.init(0, Mode::Clock, 0, 2, 0, 0, 0, 1);
        while (r.k[0].idle <= .2f && r.timer < 60)
            r.tick(tick, {0, 1});
        assert(r.k[0].idle > .2f);
        r.k[0].boost = 2;
        const float before = r.k[0].idle;
        for (int k = 0; k < 24; k++)
            r.tick(tick, {0, 1});
        assert(r.k[0].boost > 0 && r.k[0].idle > before);
    }
    // Soltar la flecha devuelve el control: girar hacia la curva vuelve a contar.
    {
        Race r;
        r.init(0, Mode::Clock, 0, 2, 0, 0, 0, 1);
        while (r.timer < 12)
            r.tick(tick, {-1, 1});
        assert(r.k[0].pin > pinLimit);
        // Soltar devuelve el volante al momento, pero lo acumulado se olvida despacio: un
        // toque suelto contra la curva no lo borra, ni tampoco un trompo.
        r.tick(tick, {0, 1});
        assert(!r.k[0].stuck && r.k[0].pin > pinLimit);
        r.k[0].spin = .5f;
        for (int n = 0; n < 30; n++)
            r.tick(tick, {1, 1});
        assert(r.k[0].pin > pinLimit);
        // Con la flecha suelta se recupera en un par de segundos.
        for (int n = 0; n < 120 * 3; n++)
            r.tick(tick, {0, 1});
        assert(r.k[0].pin < pinLimit);
    }
    // Obedecer a «¡Gira!» nunca responde «¡Suelta la flecha!», se venga de apoyar o de aporrear.
    {
        int asked = 0;
        for (int id = 0; id < tracks; id++)
            for (int aid = 1; aid <= 2; aid++)
                for (bool mash : {false, true})
                    for (int side : {-1, 1}) {
                        Race r;
                        r.init(id, Mode::Clock, 0, aid, 0, 0, 0, 1);
                        const auto& p = r.k[0];
                        int n = 0;
                        while (r.timer < 90) {
                            while (p.warn <= 0 && r.timer < 90)
                                r.tick(tick, {!mash || n++ % 20 < 10 ? float(side) : 0.f, 1});
                            while (!p.coax() && r.timer < 90)
                                r.tick(tick, {0, 1});
                            // Un tercio de segundo para reaccionar. Si la curva ya ha pasado, no se mide.
                            for (int k = 0; k < 40; k++)
                                r.tick(tick, {0, 1});
                            const float bend = r.track.curvature(p.s + 4, 17);
                            if (!p.coax() || fabsf(bend) < .009f)
                                continue;
                            asked++;
                            for (int k = 0; k < 30; k++) {
                                r.tick(tick, {std::copysign(1.f, bend), 1});
                                assert(p.warn <= 0);
                            }
                            assert(!p.coax());
                        }
                    }
        printf("Obedecer al aviso de girar: %d veces sin aviso contrario.\n", asked);
        assert(asked > 50);
    }
    // Con ayuda, cruzar deprisa hacia el atajo no choca con la punta del separador. Sin ella, sí.
    for (int id = 0; id < tracks; id++)
        for (int aid : {0, 1, 2}) {
            int hits = 0;
            for (float back = 1; back < 14; back += .5f) {
                Race r;
                r.init(id, Mode::Clock, 0, aid, 0, 0, 0, 1);
                r.start = 0;
                auto& p = r.k[0];
                const auto& cut = r.track.shortcut;
                float tip = 0;
                while (!cut.divider(tip) && tip < r.track.length)
                    tip += .25f;
                p.s = r.track.length + tip - back;
                p.d = cut.side * (r.track.half - back * .5f);
                p.yaw = cut.side * .5f;
                p.speed = 34;
                for (int k = 0; k < 60; k++) {
                    r.tick(tick, {cut.side, 1});
                    hits += p.bump > .25f;
                }
            }
            assert(aid ? !hits : hits > 0);
        }
    // Entrar pronto al atajo, con turbo y derrapando, tampoco acaba en el muro que aún no se ha abierto.
    for (int id = 0; id < tracks; id++)
        for (int aid = 1; aid <= 2; aid++)
            for (float back = 40; back < 80; back += 4)
                for (float lane : {-3.f, 0.f, 3.f})
                    for (float speed : {25.f, 36.f}) {
                        Race r;
                        r.init(id, Mode::Clock, 0, aid, 0, 0, 0, 1);
                        r.start = 0;
                        auto& p = r.k[0];
                        const auto& cut = r.track.shortcut;
                        p.s = r.track.length + cut.center - back;
                        p.d = lane;
                        p.speed = speed;
                        for (int k = 0; k < 150; k++) {
                            p.boost = 1;
                            r.tick(tick, {cut.side, 1, false, true});
                            assert(p.bump <= .25f);
                        }
                    }
    // Los rivales que toman el atajo rodean la punta del separador y salen antes de que se cierre.
    {
        int passes = 0, clean = 0;
        for (int id = 0; id < tracks; id++)
            for (int level = 1; level < 3; level++)
                for (uint32_t seed = 1; seed <= 3; seed++) {
                    Race r;
                    r.init(id, Mode::Quick, level, 2, 0, 0, 0, seed);
                    bool inside[pilots] = {}, hurt[pilots] = {}, took[pilots] = {};
                    while (r.k[0].finish <= 0 && r.timer < 200) {
                        r.tick(tick, {0, 1});
                        for (int j = 1; j < pilots; j++) {
                            const auto& p = r.k[j];
                            const bool near = fabsf(r.track.delta(p.s, r.track.shortcut.center)) < 60;
                            if (near && !inside[j])
                                hurt[j] = took[j] = false;
                            if (near) {
                                hurt[j] = hurt[j] || p.bump > .25f;
                                took[j] = took[j] || p.d * r.track.shortcut.side > r.track.half + 1;
                            }
                            if (!near && inside[j] && took[j]) {
                                passes++;
                                clean += !hurt[j];
                            }
                            inside[j] = near;
                        }
                    }
                }
        printf("Rivales en los atajos: %d de %d pasos sin golpes.\n", clean, passes);
        assert(passes > 200 && clean * 10 >= passes * 9);
    }
    // El tomate alcanza al rival que persigue, también si estaba lejos.
    for (float ahead : {30.f, 110.f, 150.f}) {
        Race r;
        r.init(0, Mode::Quick, 0, 2, 0, 0, 0, 1);
        r.start = 0;
        for (int j = 0; j < 8; j++) {
            r.k[j].s = j == 1 ? 60 + ahead : j ? 55 - 6 * j : 60;
            r.k[j].speed = 25;
            r.k[j].item = None;
        }
        r.k[0].item = Tomato;
        bool hit = false;
        for (int k = 0; k < 120 * 9 && !hit; k++) {
            r.tick(tick, {0, 1, false, false, !k});
            r.k[1].shield = 0;
            hit = r.k[1].spin > 0;
        }
        assert(hit);
    }
    // Quien deja pasar las curvas de un lado sin girar queda marcado hasta que gira a los dos.
    {
        Race r;
        r.init(0, Mode::Clock, 0, 2, 0, 0, 0, 1);
        while (r.timer < 40)
            r.tick(tick, {0, 1});
        assert(r.k[0].missed > blindTime);
        // En cuanto gira bien hacia ese lado deja de cargar con el despiste.
        while (r.track.curvature(r.k[0].s + 4, 17) > -.012f)
            r.tick(tick, {0, 1});
        r.k[0].sides = 0;
        r.k[0].missed = blindTime + 1;
        r.tick(tick, {-1, 1});
        assert(r.k[0].sides == 1 && r.k[0].missed < blindTime);
    }
    // Quien ya ha girado bien a los dos lados recupera el volante al soltar: cambiar de carril
    // en las rectas no lo deja sin él en la curva siguiente.
    {
        Race r;
        r.init(0, Mode::Clock, 0, 2, 0, 0, 0, 1);
        auto& p = r.k[0];
        while (p.sides != 3 && r.timer < 90) {
            const float bend = r.track.curvature(p.s + 4, 17);
            r.tick(tick, {fabsf(bend) > .009f ? std::copysign(1.f, bend) : 0.f, 1});
        }
        assert(p.sides == 3);
        p.pin = pinLimit + pinHold;
        r.tick(tick, {0, 1});
        assert(p.pin <= pinLimit);
        // Una sola flecha a ciegas durante toda la carrera nunca lo consigue.
        for (int side : {-1, 1}) {
            Race blind;
            blind.init(0, Mode::Clock, 0, 2, 0, 0, 0, 1);
            for (int n = 0; n < 120 * 60; n++)
                blind.tick(tick, {n % 120 < 60 ? float(side) : 0.f, 1});
            assert(blind.k[0].sides != 3);
        }
    }
    // Adelantar cambiando de carril no anula la flecha ni frena casi la carga de quien ya conduce.
    {
        Race r;
        r.init(1, Mode::Clock, 2, 2, 0, 0, 0, 1);
        auto& p = r.k[0];
        r.start = 0;
        p.sides = 3;
        for (int n = 0; n < 120 * 5; n++) {
            // Recta fija: solo cuenta la regla, no el circuito.
            p.s = 20;
            const float lane = n / 120 % 2 ? 1.f : -1.f;
            r.tick(tick, {n % 120 < 72 ? lane : 0.f, 1});
            assert(!p.stuck);
        }
        assert(p.stray < strayFull);
    }
    // Tampoco gana mantener Derrape con esos toques. A quien ya conduce le carga entero, y en
    // contrarreloj también desde el principio.
    int blindDrift = 0;
    for (int id = 0; id < tracks; id++)
        for (int car : {0, 3, 5}) {
            Race r;
            r.init(id, Mode::Quick, 0, 2, 0, car, 0, 31 + car);
            for (int n = 0; r.k[0].finish <= 0 && r.timer < 260; n++)
                r.tick(tick, {n % 120 < 60 ? -1.f : 0.f, 1, false, true, r.k[0].item && n % 120 == 60});
            blindDrift += r.position() == 1;
        }
    printf("Derrape mantenido con toques a ciegas en Paseo: %d victorias de 24.\n", blindDrift);
    assert(blindDrift <= 5);
    // Dar toques a una flecha sin mirar tampoco gana, aunque casi todas las curvas giren a ese lado.
    int taps[2] = {};
    for (int turn : {-1, 1})
        for (int id = 0; id < tracks; id++)
            for (uint32_t seed = 1; seed <= 3; seed++) {
                Race r;
                r.init(id, Mode::Quick, 0, 2, int(seed + id) % 8, int(seed + id) % cars, 0,
                       seed * 104729 + id);
                float wait = 0;
                while (!r.ended && r.timer < 260) {
                    const auto& p = r.k[0];
                    wait = p.item && !p.take && !p.spin ? wait + tick : 0;
                    const bool tap = wait > .8f;
                    if (tap)
                        wait = 0;
                    r.tick(tick, {fmodf(r.timer, .98f) < .9f ? float(turn) : 0.f, 1, false, false, tap});
                }
                taps[turn > 0] += r.position() == 1;
            }
    printf("Toques a ciegas a una flecha en Paseo: %d y %d victorias de 24.\n", taps[0], taps[1]);
    assert(taps[0] <= 5 && taps[1] <= 5);
    // Una flecha que no cuenta tampoco carga el derrape: dejarla pulsada y aporrear Derrape no gana.
    int mash = 0;
    for (int id = 0; id < tracks; id++)
        for (uint32_t seed = 1; seed <= 3; seed++) {
            Race r;
            r.init(id, Mode::Quick, 0, 2, int(seed + id) % 8, int(seed + id) % cars, 0, seed * 15485863 + id);
            float wait = 0;
            while (!r.ended && r.timer < 260) {
                const auto& p = r.k[0];
                wait = p.item && !p.take && !p.spin ? wait + tick : 0;
                const bool tap = wait > .8f;
                if (tap)
                    wait = 0;
                r.tick(tick, {-1, 1, false, fmodf(r.timer, 1.f) < .8f, tap});
            }
            mash += r.position() == 1;
        }
    printf("Flecha fija y Derrape a pulsos en Paseo: %d victorias de 24.\n", mash);
    assert(mash <= 5);
    // El muro no castiga al kart que un rival acaba de empujar contra él.
    for (float shoved : {0.f, .3f}) {
        Race r;
        r.init(0, Mode::Clock, 1, 2, 0, 0, 0, 7);
        while (r.start > 0 || r.k[0].speed < 25)
            r.tick(tick, {0, 1});
        auto& p = r.k[0];
        p.d = r.track.width(p.s, 1) + .5f;
        p.shoved = shoved;
        const float before = p.speed;
        r.tick(tick, {0, 1});
        assert(shoved ? p.speed > before * .95f && p.bump <= 0 : p.speed < before * .7f && p.bump > 0);
    }
    // Alternar flechas largas con Derrape sin mirar la pista tampoco da para ganar.
    {
        int blind = 0;
        for (int id = 0; id < tracks; id++)
            for (uint32_t seed = 1; seed <= 6; seed++) {
                Race r;
                r.init(id, Mode::Quick, 0, 2, int(seed), int(seed) % cars, 0, seed * 6007 + id);
                Random rng;
                rng.s = seed * 97 + id;
                float next = rng.range(0, 2), wait = 0, side = seed % 2 ? 1 : -1;
                bool on = false;
                while (!r.ended && r.timer < 260) {
                    if (r.timer >= next) {
                        on = !on;
                        side = on ? -side : side;
                        next = r.timer + (on ? 1.8f : 1.5f) * rng.range(.75f, 1.25f);
                    }
                    const auto& p = r.k[0];
                    wait = p.item && !p.take && !p.spin ? wait + tick : 0;
                    const bool tap = wait > .7f;
                    r.tick(tick, {on ? side : 0, 1, false, on, tap});
                }
                blind += r.position() == 1;
            }
        printf("Flechas largas alternas con Derrape en Paseo: %d victorias de 48.\n", blind);
        assert(blind <= 9);
    }
    // Quien gira bien no se lleva golpes al salir del atajo entre rivales, aunque lo rocen.
    {
        int hits = 0;
        for (int id = 0; id < tracks; id++)
            for (uint32_t seed = 1; seed <= 6; seed++) {
                Race r;
                r.init(id, Mode::Quick, 1, 2, 0, int(seed) % cars, 0, seed * 7919 + id);
                bool struck = false;
                while (r.k[0].finish <= 0 && r.timer < 200) {
                    const auto& p = r.k[0];
                    const float cur = r.track.curvature(p.s + p.speed * .3f, 8);
                    r.tick(tick, {fabsf(cur) > .004f ? std::copysign(1.f, cur) : 0.f, 1});
                    hits += p.bump > .25f && !struck;
                    struck = p.bump > .25f;
                }
            }
        printf("Golpes girando en Sport: %d en 48 carreras.\n", hits);
        assert(hits <= 3);
    }
    // El separador del atajo tampoco castiga a quien un rival acaba de empujar contra él.
    // Recién soltada la flecha el volante aún conserva algo de giro: tampoco cuenta.
    for (auto [pushed, rest] : {std::pair{false, 0.f}, {true, 0.f}, {true, .2f}}) {
        Race r;
        r.init(0, Mode::Clock, 1, 2, 0, 0, 0, 7);
        while (r.start > 0 || r.k[0].speed < 25)
            r.tick(tick, {0, 1});
        auto& p = r.k[0];
        const auto& cut = r.track.shortcut;
        p.s = cut.center;
        p.d = cut.side * (r.track.half - .8f);
        p.yaw = 0;
        p.steer = rest * cut.side;
        p.shoved = pushed ? .3f * cut.side : 0;
        const float before = p.speed;
        r.tick(tick, {0, 1});
        assert(cut.divider(r.track.local(p.s)));
        assert(pushed ? p.speed > before * .95f && p.bump <= 0 : p.speed < before * .7f && p.bump > 0);
    }
    // Con el volante suelto y sin objetos, una de cada diez como mucho. Los objetos de cola
    // dan alguna más en Paseo, sin pasar de una de cada cinco.
    for (auto& level : wins)
        assert(level[0] * 10 <= races && level[1] * 5 <= races);
    printf("Rivales: %.1f s en Paseo, %.1f s en Sport y %.1f s en Experto. Sin girar, %d y %d victorias de "
           "%d; usando los objetos, %d y %d.\n",
           mean[0], mean[1], mean[2], wins[0][0], wins[1][0], races, wins[0][1], wins[1][1]);
}
// Con ayuda al giro, mantener flecha y Derrape durante toda la curva no acaba contra el muro.
void guard() {
    int hits[3] = {};
    for (int aid = 0; aid <= 2; aid++)
        for (int id = 0; id < tracks; id++) {
            Race r;
            r.init(id, Mode::Clock, 0, aid, 0, 0, 0, 1);
            r.start = 0;
            const auto& p = r.k[0];
            float last = 0;
            while (p.lap < 1 && r.timer < 120) {
                float c = r.track.curvature(p.s + 4, 17), ahead = r.track.curvature(p.s + 12, 20);
                float dir = fabsf(c) > .008f       ? std::copysign(1.f, c)
                            : fabsf(ahead) > .012f ? std::copysign(1.f, ahead)
                                                   : 0;
                r.tick(tick, {dir, 1, false, dir != 0 && p.speed > 11});
                hits[aid] += p.bump > last;
                last = p.bump;
            }
            assert(p.lap == 1);
        }
    printf(
        "Derrape mantenido en ocho vueltas: %d golpes de muro con ayuda Alta, %d con Suave y %d sin ayuda.\n",
        hits[2], hits[1], hits[0]);
    assert(hits[2] <= 3 && hits[1] <= 4 && hits[0] > 100);
}
// Un dispositivo que no sostiene el ritmo pasa a saltar un refresco más, y uno que sí, no.
void cadence() {
    const double period = 1 / 60.;
    Cadence ok;
    for (int f = 0; f < 2000; f++)
        assert(!ok.feed(f % 10 ? period : period * 2, period));
    assert(!ok.level);
    // Una de cada tres imágenes tarda dos refrescos: tres tandas después baja el ritmo.
    Cadence slow;
    int changed = -1;
    for (int f = 0; f < 2000 && changed < 0; f++)
        if (slow.feed(f % 3 ? period : period * 2, period))
            changed = f;
    assert(slow.level == 1 && fabs(changed * period * 4 / 3 - 3) < .15);
    // Tarda lo mismo a cualquier ritmo de pantalla.
    for (double hz : {60., 90., 120.}) {
        Cadence late;
        double spent = 0;
        while (!late.feed(1 / 30., 1 / hz) && spent < 30)
            spent += 1 / 30.;
        assert(spent > 2.8 && spent < 3.2);
    }
    // Con el intervalo nuevo va en hora y no sigue bajando. Las pausas no cuentan.
    for (int f = 0; f < 2000; f++)
        assert(!slow.feed(f == 500 ? 3. : period * 2, period * 2));
    assert(slow.level == 1);
    // Nunca más de cuatro escalones: a 144 Hz son 60, 48, 36 y 30.
    Cadence worst;
    for (int f = 0; f < 5000; f++)
        worst.feed(1 / 12., period);
    assert(worst.level == Cadence::most);
    // Un perfil nuevo empieza en Paseo con ayuda Alta.
    Profile fresh;
    assert(fresh.skill == 0 && fresh.aid == 2);
}
// Con teclado o mando se llega a todos los botones de cada pantalla y se puede conducir.
void keyboard() {
    auto reachable = [](Game& g) {
        std::set<std::pair<int, int>> all, seen;
        for (auto& b : g.buttons)
            if (b.act != Act::Rotate)
                all.insert({int(b.act), b.value});
        g.keyFocus = true;
        g.focusDefault();
        vector<std::pair<int, int>> queue{{int(g.focusAct), g.focusValue}};
        seen.insert(queue[0]);
        while (!queue.empty()) {
            auto at = queue.back();
            queue.pop_back();
            for (Key k : {Key::Left, Key::Right, Key::Up, Key::Down}) {
                g.focusAct = Act(at.first);
                g.focusValue = at.second;
                g.key(k, true);
                g.key(k, false);
                std::pair<int, int> to{int(g.focusAct), g.focusValue};
                if (seen.insert(to).second)
                    queue.push_back(to);
            }
        }
        if (seen != all)
            for (auto& b : all)
                if (!seen.count(b))
                    fprintf(stderr, "Sin foco posible: pantalla %d, botón %d/%d\n", int(g.page), b.first,
                            b.second);
        assert(seen == all);
        g.focusDefault();
    };
    for (V size : {V{1280, 720}, V{1024, 768}, V{1560, 720}}) {
        Game g;
        g.init();
        g.resize({size.x, size.z});
        g.profile.tutorial = false;
        // La primera tecla solo enseña el foco. La segunda acepta «Jugar».
        g.key(Key::Accept, true);
        assert(g.page == Page::Home && g.keyFocus && g.focusAct == Act::Play);
        reachable(g);
        for (Act menu : {Act::Options, Act::Records, Act::Garage, Act::Learn}) {
            g.action(menu);
            reachable(g);
            // El foco inicial cae en la acción principal: «Listo» en el garaje y la primera fila en ajustes.
            if (menu == Act::Garage)
                assert(g.focusAct == Act::Back);
            if (menu == Act::Options) {
                const Button* first = g.focused();
                assert(first && first->act != Act::Back);
                for (auto& b : g.buttons)
                    assert(b.act == Act::Back || b.pos.z >= first->pos.z - 1);
            }
            g.key(Key::Cancel, true);
            if (g.page != Page::Home)
                g.change(Page::Home);
        }
        g.profile.tutorial = false;
        g.key(Key::Accept, true);
        assert(g.page == Page::Modes);
        reachable(g);
        assert(g.focusAct == Act::PickMode && g.focusValue == int(Mode::Quick));
        g.action(Act::PickMode, int(Mode::Cup));
        reachable(g);
        assert(g.focusAct == Act::Start);
        g.key(Key::Cancel, true);
        assert(g.page == Page::Modes);
        g.action(Act::PickMode, int(Mode::Quick));
        reachable(g);
        assert(g.focusAct == Act::Start);
        g.key(Key::Accept, true);
        assert(g.page == Page::Intro);
        waitFor(g, introDuration + 4);
        assert(g.page == Page::Running && !g.race.start);
        // Conducción: flechas, derrape, freno, objeto y pausa.
        g.key(Key::Left, true);
        g.key(Key::Drift, true);
        assert(g.control().turn < 0 && g.control().drift);
        g.key(Key::Left, false);
        g.key(Key::Right, true);
        g.key(Key::Drift, false);
        assert(g.control().turn > 0 && !g.control().drift);
        g.key(Key::Cancel, true);
        assert(g.control().brake && g.page == Page::Running);
        g.key(Key::Cancel, false);
        g.key(Key::Right, false);
        g.race.k[0].item = Boost;
        g.race.k[0].waiting = 0;
        g.key(Key::Item, true);
        g.key(Key::Item, false);
        waitFor(g, .2f);
        assert(g.race.k[0].item == None && g.race.k[0].boost > 0);
        // El botón A del mando usa el objeto con aceleración automática y acelera con la manual.
        g.race.k[0].item = Shield;
        g.race.k[0].waiting = 0;
        g.key(Key::Main, true);
        g.key(Key::Main, false);
        waitFor(g, .2f);
        assert(g.race.k[0].item == None && g.race.k[0].shield > 0);
        g.profile.automatic = false;
        g.race.k[0].item = Shield;
        g.race.k[0].shield = 0;
        assert(!g.control().gas);
        g.key(Key::Main, true);
        waitFor(g, .2f);
        assert(g.control().gas == 1 && g.race.k[0].item == Shield && !g.race.k[0].shield);
        g.key(Key::Main, false);
        assert(!g.control().gas);
        g.key(Key::Item, true);
        g.key(Key::Item, false);
        waitFor(g, .2f);
        assert(g.race.k[0].item == None);
        // Cambiar el tamaño de la pantalla no suelta las teclas ni la palanca, que siguen pulsadas.
        g.key(Key::Main, true);
        g.resize(g.screen);
        assert(g.control().gas == 1);
        Screen other = g.screen;
        other.size(g.screen.width + 40, g.screen.height);
        g.resize(other);
        assert(g.control().gas == 1);
        // Tampoco pausar con el dedo y volver.
        g.action(Act::Pause);
        g.action(Act::Resume);
        assert(g.page == Page::Running && g.control().gas == 1);
        // Con aceleración manual y nadie tocando, la carrera se pausa sola.
        g.keys = {};
        g.key(Key::Left, true);
        waitFor(g, idlePause + 2);
        assert(g.page == Page::Running);
        g.key(Key::Left, false);
        waitFor(g, idlePause - 2);
        assert(g.page == Page::Running);
        waitFor(g, 3);
        assert(g.page == Page::Pause);
        g.key(Key::Pause, true);
        g.key(Key::Pause, false);
        g.profile.automatic = true;
        waitFor(g, 3);
        assert(g.page == Page::Running && g.race.k[0].speed > 5);
        // Una tecla mantenida sigue contando al volver de la pausa por teclas.
        g.key(Key::Left, true);
        g.key(Key::Pause, true);
        g.key(Key::Pause, false);
        assert(g.page == Page::Pause);
        g.key(Key::Pause, true);
        g.key(Key::Pause, false);
        assert(g.page == Page::Running && g.control().turn < 0);
        g.key(Key::Pause, true);
        g.key(Key::Pause, false);
        assert(g.page == Page::Pause);
        reachable(g);
        assert(g.focusAct == Act::Resume);
        g.action(Act::Reset);
        assert(g.page == Page::Retire);
        reachable(g);
        assert(g.focusAct == Act::Back);
        g.key(Key::Accept, true);
        assert(g.page == Page::Pause);
        g.key(Key::Pause, true);
        g.key(Key::Pause, false);
        assert(g.page == Page::Running);
        // Una interrupción de Android sí suelta las teclas, como los dedos.
        g.key(Key::Left, true);
        assert(g.control().turn < 0);
        g.pause();
        assert(g.page == Page::Pause && !g.held(Act::Left));
        g.action(Act::Resume);
        assert(g.page == Page::Running && !g.control().turn);
        // Tocar la pantalla retira el resaltado.
        finger(g, 0, 0, Act::Left);
        assert(!g.keyFocus);
        finger(g, 0, 1, Act::Left);
        g.race.k[0].s = g.race.track.length * laps - 4;
        g.race.k[0].lap = laps - 1;
        runTo(g, g.race.track.length * laps + 1, false);
        assert(g.page == Page::Finish && g.since < finishGuard);
        // La tecla del objeto o del freno al cruzar la meta no se salta los resultados.
        g.keyFocus = true;
        g.layout();
        for (Key k : {Key::Accept, Key::Item, Key::Cancel, Key::Pause}) {
            g.key(k, true);
            g.key(k, false);
            assert(g.page == Page::Finish);
        }
        waitFor(g, finishGuard + .05f);
        reachable(g);
        assert(g.focusAct == Act::Replay);
        g.key(Key::Gas, true);
        g.key(Key::Accept, true);
        g.key(Key::Accept, false);
        assert(g.page == Page::Intro || g.page == Page::Running);
        assert(g.held(Act::Gas));
    }
    puts("Teclado y mando: foco en todos los botones de tres formatos, conducción, objeto y pausa.");
}
// Los toques de conducción al cruzar la meta no deben pulsar los botones de resultados.
// El contacto entre karts, el sonido del derrape y el aviso de girar.
void contacts() {
    Race r;
    r.init(0, Mode::Quick, 1, 2, 0, 0, 0);
    r.start = 0;
    auto& k = r.k[0];
    float straight = -1, bend = -1, way = 1;
    for (float at = 60; at < r.track.length - 80; at += 1) {
        float most = 0, first = r.track.curvature(at + 4, 17), least = 1;
        for (float ahead = 0; ahead <= 28; ahead += 4) {
            float c = r.track.curvature(at + ahead + 4, 17);
            most = std::max(most, fabsf(c));
            if (ahead <= 12)
                least = std::min(least, c * std::copysign(1.f, first));
        }
        if (straight < 0 && most < .5f * driftCurve)
            straight = at;
        if (bend < 0 && least > .015f) {
            bend = at;
            way = std::copysign(1.f, first);
        }
    }
    assert(straight > 0 && bend > 0);
    for (int i = 1; i < pilots; i++)
        r.k[i].s = k.s + 300 + 12 * i;
    // Derrapar en recta suena una vez, no en cada paso, y se anuncia aunque no cargue.
    k.s = straight;
    k.d = 0;
    k.speed = 20;
    Drive slide{};
    slide.turn = -1;
    slide.gas = 1;
    slide.drift = true;
    int slides = 0;
    for (int n = 0; n < 60; n++) {
        r.tick(tick, slide);
        for (auto e : r.sounds)
            slides += e.sound == Sound::Slide;
        r.sounds.clear();
    }
    assert(slides == 1 && k.slide && k.drift == 0);
    slide.drift = false;
    r.tick(tick, slide);
    assert(!k.slide && !k.boost);
    // Con ayuda al giro, soltar el volante en una curva enciende el aviso; girar lo apaga.
    k.s = bend;
    k.d = 0;
    k.speed = 20;
    Drive hands{};
    hands.gas = 1;
    for (int n = 0; n < 120; n++) {
        if (r.track.curvature(k.s + 4, 17) * way < .015f)
            k.s = bend;
        r.tick(tick, hands);
    }
    assert(k.idle > .8f);
    hands.turn = way;
    r.tick(tick, hands);
    assert(k.idle == 0);
    auto onBend = [&]() {
        if (r.track.curvature(k.s + 4, 17) * way < .015f)
            k.s = bend;
        k.d = 0;
    };
    // Tras un turbo de derrape, el siguiente derrape no carga hasta que el impulso se agota
    // y pasa el respiro: encadenar derrapes en una curva no da turbo continuo.
    k.s = bend;
    k.speed = 20;
    k.yaw = k.steer = k.cool = 0;
    Drive chain{};
    chain.turn = way;
    chain.gas = 1;
    chain.drift = true;
    for (int n = 0; n < 240 && k.drift < .5f; n++) {
        onBend();
        r.tick(tick, chain);
    }
    assert(k.drift >= .5f && k.drift < 1.35f);
    chain.drift = false;
    r.tick(tick, chain);
    assert(k.boost > .7f && k.cool > k.boost + driftRest - .05f && k.drift == 0);
    chain.drift = true;
    for (int n = 0; n < 150; n++) {
        onBend();
        r.tick(tick, chain);
    }
    assert(k.slide && k.drift == 0 && k.cool > 0);
    for (int n = 0; n < 480 && k.cool > 0; n++) {
        onBend();
        r.tick(tick, chain);
    }
    assert(k.cool == 0 && k.boost == 0);
    for (int n = 0; n < 30; n++) {
        onBend();
        r.tick(tick, chain);
    }
    assert(k.drift > .1f);
    chain.drift = false;
    r.tick(tick, chain);
    k.boost = k.cool = k.yaw = k.steer = 0;
    // Frenar con el derrape cargado lo descarta: ni suena el turbo ni deja espera.
    k.drift = 1.5f;
    r.sounds.clear();
    r.tick(tick, {1, 1, true, true});
    assert(!k.drift && !k.boost && !k.cool);
    for (auto e : r.sounds)
        assert(e.sound != Sound::Turbo);
    // La bocina de un rival que alcanza al jugador también suena.
    r.sounds.clear();
    r.k[2].s = k.s + 5;
    r.k[2].d = k.d;
    r.k[2].item = Horn;
    r.activate(2);
    int honks = 0;
    for (float wait = 0; wait < hornDelay + .05f; wait += tick) {
        r.k[2].s = k.s + 5;
        r.k[2].d = k.d;
        r.tick(tick, {});
        for (auto e : r.sounds)
            honks += e.sound == Sound::Honk;
        r.sounds.clear();
    }
    assert(honks == 1 && k.spin > 0);
    k.spin = k.safe = k.bump = 0;
    r.k[2].s = k.s + 300;
    // En Paseo la bocina de un rival no alcanza al jugador. La del jugador sí a los rivales.
    {
        Race easy;
        easy.init(0, Mode::Quick, 0, 2, 0, 0, 0);
        easy.start = 0;
        for (int i = 1; i < pilots; i++)
            easy.k[i].s = 300 + 20 * i;
        easy.k[0].s = easy.k[2].s - 5;
        easy.k[3].s = easy.k[2].s + 6;
        easy.k[0].d = easy.k[3].d = easy.k[2].d;
        easy.k[2].item = Horn;
        easy.activate(2);
        assert(!easy.k[0].spin && easy.k[3].spin > 0 && easy.sounds.empty());
        easy.k[0].item = Horn;
        easy.activate(0);
        assert(easy.k[2].spin > 0);
    }
    // Dos karts solapados se separan poco a poco: ni salto lateral ni solape eterno.
    auto& rival = r.k[1];
    k.s = straight;
    rival.s = straight + .5f;
    k.d = 0;
    rival.d = .3f;
    k.speed = rival.speed = 18;
    float worst = 0;
    for (int n = 0; n < 60; n++) {
        float before = k.d, other = rival.d;
        r.tick(tick, {0, 1});
        worst = std::max({worst, fabsf(k.d - before), fabsf(rival.d - other)});
    }
    assert(worst < pushStep + .04f && fabsf(k.d - rival.d) > 1.5f);
    puts("Roces sin salto lateral, derrape en recta con un solo sonido y aviso de girar comprobados.");
}
// Con teclas, el foco no salta a una fila ajena cuando no hay nada en esa dirección.
void focusRows() {
    Game g;
    g.init();
    g.profile.tutorial = false;
    g.change(Page::Options);
    g.step(1.f / 60);
    g.key(Key::Down, true);
    g.key(Key::Down, false);
    for (Act row : {Act::Mirror, Act::Music, Act::Sound, Act::Ghost}) {
        g.focusAct = row;
        g.focusValue = 0;
        for (Key side : {Key::Left, Key::Right}) {
            g.key(side, true);
            g.key(side, false);
            // Como mucho alcanza el botón de volver, nunca la ayuda al giro de otra fila.
            assert(g.focusAct == row || g.focusAct == Act::Back);
            g.focusAct = row;
            g.focusValue = 0;
        }
    }
    g.focusAct = Act::Music;
    g.key(Key::Up, true);
    g.key(Key::Up, false);
    // Sobre la música está la fila de los mandos y, sobre ella, la ayuda al giro.
    assert(g.focusAct == Act::Mirror);
    g.key(Key::Up, true);
    g.key(Key::Up, false);
    assert(g.focusAct == Act::Aid);
    puts("Foco de teclado sin saltos a filas ajenas en los ajustes.");
}
// Un rival que quiere pasar al otro lado de un kart espera a tener sitio en vez de empujarlo.
void besides() {
    for (float side : {-1.f, 1.f}) {
        Race r;
        r.init(4, Mode::Quick, 1, 2, 0, 0, 0);
        r.start = 0;
        for (int i = 2; i < pilots; i++)
            r.k[i].s = 400 + 15 * i;
        auto &k = r.k[0], &rival = r.k[1];
        // Una recta del circuito.
        float s = 20;
        while (fabsf(r.track.curvature(s + 20, 60)) > .002f)
            s += 2;
        k.s = rival.s = s;
        k.d = 0;
        rival.d = 1.9f * side;
        k.speed = rival.speed = 26;
        rival.target = -3 * side;
        rival.think = 9;
        float touching = 0;
        for (int i = 0; i < 180; i++) {
            rival.s = k.s;
            r.tick(tick, {0, 1});
            touching += fabsf(rival.d - k.d) < 1.85f ? tick : 0;
            assert((rival.d - k.d) * side > 0);
        }
        assert(touching < .3f && fabsf(k.d) < 1);
    }
    puts("Rivales que no empujan al kart que llevan al lado.");
}
// Dedos que ya estaban puestos, toques cancelados y pulgares que resbalan hasta el objeto.
void restingFingers() {
    Game g;
    g.init();
    g.profile.tutorial = false;
    g.begin(false);
    waitFor(g, 4);
    auto& k = g.race.k[0];
    const V brake = center(g, Act::Brake), drift = center(g, Act::Drift), use = center(g, Act::Use);
    const float reach = g.find(Act::Use)->half.x;
    // Seguir con el pulgar quieto en el freno frena sin tener que moverlo.
    g.touch(0, 0, brake.x, brake.z);
    tap(g, Act::Pause);
    tap(g, Act::Resume);
    assert(g.page == Page::Running && g.held(Act::Brake));
    g.touch(1, 0, brake.x, brake.z);
    assert(!g.held(Act::Brake));
    // Uno levantado durante la pausa ya no cuenta, ni uno puesto sobre el objeto.
    g.touch(0, 0, brake.x, brake.z);
    g.touch(0, 2, use.x, use.z);
    g.useTap = false;
    tap(g, Act::Pause);
    g.touch(1, 0, brake.x, brake.z);
    tap(g, Act::Resume);
    assert(!g.held(Act::Brake) && !g.held(Act::Use) && !g.useTap);
    g.touch(1, 2, use.x, use.z);
    // Un toque cancelado no suelta la tecla.
    g.key(Key::Right, true);
    g.touch(0, 0, drift.x, drift.z);
    g.touch(3, 0, 0, 0);
    assert(g.held(Act::Right) && !g.held(Act::Drift));
    g.key(Key::Right, false);
    // La palma que el sistema anula suelta solo su toque y no pulsa el botón que tapaba.
    const V pause = center(g, Act::Pause);
    g.touch(0, 0, drift.x, drift.z);
    g.touch(0, 1, pause.x, pause.z);
    g.touch(4, 1, pause.x, pause.z);
    assert(g.page == Page::Running && g.held(Act::Drift));
    g.touch(1, 0, drift.x, drift.z);
    // Del derrape al objeto: el borde de su zona no lo usa, y sin objeto tampoco el centro.
    k.item = Shield;
    k.take = 0;
    g.touch(0, 0, drift.x, drift.z);
    g.touch(2, 0, use.x, use.z + reach * .95f);
    assert(!g.useTap && g.held(Act::Drift));
    k.item = None;
    g.touch(2, 0, use.x, use.z);
    assert(!g.useTap && g.held(Act::Drift));
    k.item = Shield;
    g.touch(2, 0, use.x, use.z);
    assert(g.useTap && !g.held(Act::Drift));
    // El atrás del mando o del sistema conserva la palanca, en la presentación y en carrera.
    for (bool intro : {true, false}) {
        Game q;
        q.init();
        q.profile.tutorial = false;
        q.begin(false);
        if (intro)
            q.change(Page::Intro);
        else
            waitFor(q, 5);
        assert(q.page == (intro ? Page::Intro : Page::Running));
        q.key(Key::Right, true);
        q.action(Act::Back);
        assert(q.page == Page::Pause);
        q.action(Act::Resume);
        assert(q.held(Act::Right));
    }
    puts("Dedos apoyados, toques cancelados y resbalones al objeto comprobados.");
}
// La bocina propia calla la que un rival protegido está a punto de tocar.
// Sin ayuda, corregir a toques no quita la carga del derrape.
void fairness() {
    // Girar a toques con Derrape mantenido también consigue el turbo; soltar Derrape, no.
    for (int kind = 0; kind < 4; kind++) {
        const bool hold = kind % 2 == 0;
        Race t;
        t.init(0, kind < 2 ? Mode::Clock : Mode::Quick, 1, 2, 0, 0, 0);
        t.start = 0;
        int turbos = 0;
        float phase = 0;
        while (t.elapsed < 40) {
            const float bend = t.track.curvature(t.k[0].s + 4, 17);
            const bool corner = fabsf(bend) > .01f, tap = fmodf(phase += tick, .5f) < .4f;
            const float rest = t.k[0].cool;
            t.tick(tick, {corner && tap ? std::copysign(1.f, bend) : 0, 1, false, corner && (hold || tap)});
            turbos += t.k[0].cool > rest;
        }
        assert(hold ? turbos > 2 : !turbos);
    }
    // Recolocar no libra de una bocina ya anunciada.
    for (bool honk : {false, true}) {
        Race t;
        t.init(0, Mode::Quick, 1, 2, 0, 0, 0);
        t.start = 0;
        t.k[0].speed = 5;
        t.honk = honk;
        t.recover();
        assert((t.k[0].safe > 0) == !honk);
    }
    // Un tomate para otro solo avisa si va a pasar por donde está el jugador al alcanzarlo.
    for (float lane : {0.f, 4.5f}) {
        Race t;
        t.init(0, Mode::Quick, 1, 2, 0, 0, 0);
        t.start = 0;
        for (int i = 1; i < pilots; i++) {
            t.k[i].s = 500 + 15 * i;
            t.k[i].d = lane;
        }
        t.k[0].s = 200;
        t.k[0].d = 0;
        t.k[3].s = 150;
        // Sale por el carril del jugador y gira hacia el de su objetivo.
        t.shots.push_back({178, 0, 1, 3, 2});
        t.tick(tick, {0, 1});
        assert((t.alert > 0) == (lane == 0));
    }
    // Con ayuda, quien pisa la punta del separador se aparta sin golpe y sin saltar de sitio.
    for (int id = 0; id < 8; id++)
        for (float yaw : {.2f, -.2f}) {
            Race t;
            t.init(id, Mode::Clock, 1, 2, 0, 0, 0);
            t.start = 0;
            auto& k = t.k[0];
            const auto& cut = t.track.shortcut;
            k.s = cut.center - cut.span * .29f - .1f;
            k.d = cut.side * t.track.half;
            k.yaw = yaw * cut.side;
            k.speed = 24;
            float most = 0;
            for (int j = 0; j < 60; j++) {
                const float was = k.d;
                t.tick(tick, {0, 1});
                most = std::max(most, fabsf(k.d - was));
            }
            assert(k.bump <= 0 && most < .3f && fabsf(k.d - cut.side * t.track.half) >= 1);
            assert((k.d * cut.side > t.track.half) == (yaw > 0));
        }
    // Sin ayuda, la punta del separador sí golpea, una sola vez, pero tampoco hace saltar el kart.
    for (int id = 0; id < 8; id++)
        for (float off : {-.6f, -.1f, .1f, .6f}) {
            Race t;
            t.init(id, Mode::Clock, 1, 0, 0, 0, 0);
            t.start = 0;
            auto& k = t.k[0];
            const auto& cut = t.track.shortcut;
            k.s = cut.center - cut.span * .29f - .1f;
            k.d = cut.side * (t.track.half + off);
            k.speed = 24;
            float most = 0;
            int hits = 0;
            for (int j = 0; j < 30; j++) {
                const float was = k.d, quiet = k.bump;
                t.tick(tick, {0, 1});
                most = std::max(most, fabsf(k.d - was));
                hits += k.bump > quiet;
            }
            assert(hits == 1 && k.speed < 20 && most < .3f);
            assert(fabsf(k.d - cut.side * t.track.half) >= 1);
            assert((k.d * cut.side > t.track.half) == (off > 0));
        }
    // Un rival en el lado de la pista junto al separador del atajo no gira contra él.
    for (int id = 0; id < 8; id++) {
        Race t;
        t.init(id, Mode::Quick, 2, 2, 0, 0, 0);
        t.start = 0;
        for (int i = 0; i < pilots; i++)
            t.k[i].s = t.track.shortcut.center + 200 + 12 * i;
        int one = 0;
        for (int i = 1; i < pilots; i++)
            if ((t.k[i].driver + id) % 3 == 1)
                one = i;
        assert(one);
        auto& k = t.k[one];
        const auto& cut = t.track.shortcut;
        k.s = cut.center - cut.span * .28f;
        k.d = cut.side * (t.track.half - 1.6f);
        k.speed = 24;
        int bumps = 0;
        while (cut.divider(t.track.local(k.s))) {
            const float was = k.bump;
            t.tick(tick, {0, 1});
            bumps += k.bump > was;
        }
        assert(!bumps);
    }
    Race r;
    r.init(0, Mode::Quick, 1, 2, 0, 0, 0);
    r.start = 0;
    for (int i = 2; i < pilots; i++)
        r.k[i].s = 500 + 15 * i;
    r.k[0].s = 200;
    r.k[1].s = 196;
    r.k[0].item = r.k[1].item = Horn;
    r.k[1].safe = 2;
    r.k[1].charge = .4f;
    r.activate(0);
    assert(!r.k[1].charge && !r.k[1].item && !r.k[1].spin);
    for (int i = 0; i < 120; i++)
        r.tick(tick, {0, 1});
    assert(!r.k[0].spin);
    for (int aid : {0, 2}) {
        Race t;
        t.init(0, Mode::Quick, 1, aid, 0, 0, 0);
        t.start = 0;
        t.k[0].sides = 3;
        float s = 0;
        // Una recta: ninguna de las dos flechas apunta a una curva.
        while (fabsf(t.track.curvature(s + 20, 60)) > .002f)
            s += 2;
        for (int i = 0; i < 360; i++) {
            t.k[0].s = s;
            t.k[0].d = t.k[0].yaw = 0;
            t.tick(tick, {i / 10 % 2 ? 1.f : -1.f, 1});
        }
        assert((t.k[0].flutter > flutterLimit) == (aid > 0));
    }
    puts("Bocina contra un rival protegido y toques sin ayuda comprobados.");
}
void finishTaps() {
    for (Act control : {Act::Drift, Act::Brake}) {
        Game g;
        g.init();
        g.profile.tutorial = false;
        g.begin(false);
        waitFor(g, 4);
        V at = center(g, control);
        g.race.k[0].s = g.race.track.length * laps - 4;
        g.race.k[0].lap = laps - 1;
        g.race.k[0].speed = 24;
        const auto starts = g.profile.starts;
        for (int f = 0; f < 150; f++) {
            // El jugador deja de pulsar medio segundo después de ver los resultados.
            if (f % 12 == 0 && (g.page == Page::Running || g.since < .5f))
                g.touch(0, 3, at.x, at.z + 25);
            if (f % 12 == 3)
                g.touch(1, 3, at.x, at.z + 25);
            g.step(1.f / 60);
            if (g.page == Page::Finish && g.since > finishGuard + .1f)
                break;
        }
        assert(g.page == Page::Finish && g.profile.starts == starts);
        tap(g, Act::Replay);
        assert(g.page == Page::Running && g.profile.starts == starts + 1);
    }
    puts("Toques de derrape y freno al cruzar la meta sin saltarse los resultados.");
}
// Un pulgar apoyado en el canto o entre las flechas sigue conduciendo.
void edgeTouches() {
    for (int margin : {0, 86}) {
        Game g;
        g.init();
        Screen s;
        s.size(1560, 720, margin, 16, 0, margin ? 22 : 0);
        g.resize(s);
        g.profile.tutorial = false;
        g.begin(false);
        checkButtons(g);
        V left = center(g, Act::Left), right = center(g, Act::Right);
        g.touch(0, 1, 1, g.screen.h - 1);
        assert(g.held(Act::Left) && !g.held(Act::Right));
        g.touch(2, 1, (left.x + right.x) * .5f + 1, left.z);
        assert(g.held(Act::Right) && !g.held(Act::Left));
        g.touch(0, 2, g.screen.w - 1, g.screen.h - 1);
        assert(g.held(Act::Drift));
        g.touch(3, 0, 0, 0);
        g.touch(0, 3, g.screen.w * .5f, g.screen.h * .5f);
        g.touch(0, 4, left.x, left.z - 190);
        assert(!g.control().turn && !g.control().drift && !g.control().brake && !g.useTap);
    }
    puts("Mandos de conducción activos hasta el borde de la pantalla y entre las flechas.");
}
// Mandos invertidos para zurdos: flechas a la derecha, pedales a la izquierda y el mismo guardado.
void leftHanded() {
    // El ajuste viaja en el octeto de la ayuda al giro: el guardado ni crece ni se recoloca.
    size_t where = 0;
    for (int aid = 0; aid <= 2; aid++) {
        Profile plain;
        plain.aid = aid;
        Profile lefty = plain;
        lefty.mirror = true;
        const auto before = plain.save(), after = lefty.save();
        assert(before.size() == after.size());
        int changed = 0;
        for (size_t j = 0; j + 4 < before.size(); j++)
            if (before[j] != after[j]) {
                changed++;
                where = j;
            }
        // Un guardado anterior, con la ayuda de 0 a 2, es el de los mandos normales.
        assert(changed == 1 && before[where] == aid && after[where] == aid + 3);
        Profile read;
        read.mirror = true;
        assert(read.load(before) && !read.mirror && read.aid == aid && read.save() == before);
        assert(read.load(after) && read.mirror && read.aid == aid && read.save() == after);
    }
    // Fuera de rango se rechaza y el perfil queda como estaba.
    auto bad = Profile{}.save();
    bad[where] = 6;
    const auto crc = crc32(0, bad.data(), bad.size() - 4);
    for (int j = 0; j < 4; j++)
        bad[bad.size() - 4 + j] = (crc >> (j * 8)) & 255;
    Profile kept;
    kept.mirror = true;
    kept.aid = 1;
    assert(!kept.load(bad) && kept.mirror && kept.aid == 1);
    auto apart = [](const Game& g) {
        for (auto& a : g.buttons)
            for (auto& b : g.buttons)
                if (a.act != b.act)
                    assert(fabsf(a.pos.x - b.pos.x) >= a.half.x + b.half.x - .01f ||
                           fabsf(a.pos.z - b.pos.z) >= a.half.z + b.half.z - .01f);
    };
    int displays[][6] = {{1280, 720, 0, 0, 0, 0}, {1560, 720, 86, 16, 0, 22}, {1024, 768, 0, 0, 0, 0},
                         {960, 480, 0, 0, 0, 0},  {800, 480, 38, 64, 18, 0},  {2400, 1080, 110, 16, 0, 28},
                         {720, 1016, 0, 0, 0, 40}};
    for (auto& d : displays) {
        Game g;
        g.init();
        Screen s;
        s.size(d[0], d[1], d[2], d[3], d[4], d[5]);
        g.resize(s);
        g.profile.tutorial = false;
        // La fila de Ajustes alterna el modo con un toque, cabe con las demás y se alcanza con teclas.
        tap(g, Act::Options);
        checkButtons(g);
        apart(g);
        tap(g, Act::Mirror);
        assert(g.profile.mirror && g.dirty);
        checkButtons(g);
        tap(g, Act::Mirror);
        assert(!g.profile.mirror);
        g.key(Key::Down, true);
        g.key(Key::Down, false);
        g.focusAct = Act::Aid;
        g.focusValue = 1;
        g.key(Key::Down, true);
        g.key(Key::Down, false);
        assert(g.focusAct == Act::Mirror);
        g.key(Key::Accept, true);
        g.key(Key::Accept, false);
        assert(g.profile.mirror);
        g.key(Key::Accept, true);
        g.key(Key::Accept, false);
        assert(!g.profile.mirror);
        g.key(Key::Down, true);
        g.key(Key::Down, false);
        assert(g.focusAct == Act::Music);
        g.key(Key::Up, true);
        g.key(Key::Up, false);
        assert(g.focusAct == Act::Mirror);
        tap(g, Act::Back);
        g.begin(false);
        const float middle = g.screen.L + g.screen.R;
        for (bool automatic : {true, false}) {
            g.profile.automatic = automatic;
            g.profile.mirror = false;
            g.layout();
            checkButtons(g);
            apart(g);
            const auto normal = g.buttons;
            g.profile.mirror = true;
            g.layout();
            checkButtons(g);
            apart(g);
            assert(g.buttons.size() == normal.size());
            for (size_t j = 0; j < normal.size(); j++) {
                const Button &a = normal[j], &b = g.buttons[j];
                assert(a.act == b.act && a.pos.z == b.pos.z && a.half.x == b.half.x && a.half.z == b.half.z);
                const bool pedal = a.act == Act::Brake || a.act == Act::Drift || a.act == Act::Gas;
                const bool wheel = a.act == Act::Left || a.act == Act::Right;
                // Los pedales se reflejan; la pausa y el objeto no se mueven.
                if (pedal)
                    assert(fabsf(a.pos.x + b.pos.x - middle) < .01f && b.pos.x < middle * .5f);
                else if (!wheel)
                    assert(a.pos.x == b.pos.x);
            }
            // Las flechas pasan a la derecha sin cambiar de orden ni de separación.
            V left = center(g, Act::Left), right = center(g, Act::Right);
            V oldLeft{}, oldRight{};
            for (auto& a : normal) {
                if (a.act == Act::Left)
                    oldLeft = a.pos;
                if (a.act == Act::Right)
                    oldRight = a.pos;
            }
            assert(left.x > middle * .5f && left.x < right.x);
            assert(fabsf(left.x + oldRight.x - middle) < .01f && fabsf(right.x + oldLeft.x - middle) < .01f);
            assert(g.find(Act::Gas) ? !automatic : automatic);
        }
        // El canto de la pantalla sigue conduciendo: ahora las flechas están a la derecha.
        g.profile.automatic = true;
        g.layout();
        waitFor(g, 4);
        assert(g.page == Page::Running);
        g.touch(0, 1, g.screen.w - 1, g.screen.h - 1);
        assert(g.held(Act::Right) && !g.held(Act::Left) && !g.held(Act::Drift));
        g.touch(0, 2, 1, g.screen.h - 1);
        assert(g.held(Act::Drift));
        assert(g.control().turn == 1 && g.control().drift);
        g.touch(3, 0, 0, 0);
        finger(g, 1, 0, Act::Left);
        assert(g.control().turn == -1);
        g.touch(3, 0, 0, 0);
    }
    // El teclado y el mando no cambian con el ajuste.
    Game g;
    g.init();
    g.profile.tutorial = false;
    g.profile.mirror = true;
    g.begin(false);
    g.key(Key::Left, true);
    assert(g.control().turn == -1);
    g.key(Key::Left, false);
    g.key(Key::Right, true);
    assert(g.control().turn == 1);
    puts("Mandos invertidos: guardado compatible, fila de ajustes y reflejo de los mandos comprobados.");
}
void interfaceTests() {
    int displays[][6] = {{1280, 720, 0, 0, 0, 0}, {960, 480, 0, 0, 0, 0},    {2400, 1080, 110, 16, 0, 28},
                         {1024, 768, 0, 0, 0, 0}, {800, 480, 38, 64, 18, 0}, {2520, 1080, 0, 150, 0, 0},
                         {720, 1016, 0, 0, 0, 40}};
    for (auto& d : displays) {
        Screen s;
        s.size(d[0], d[1], d[2], d[3], d[4], d[5]);
        Game g;
        g.init();
        g.resize(s);
        checkButtons(g);
        assert(g.back());
        tap(g, Act::Garage);
        checkButtons(g);
        for (int i = 0; i < 8; i++) {
            tap(g, Act::Choose, i);
            for (int j = 0; j < cars; j++) {
                tap(g, Act::Model, j);
                assert(g.profile.chosen.driver == i && g.profile.chosen.car == j);
            }
        }
        tap(g, Act::Paint, 2);
        tap(g, Act::Paint, 7);
        assert(g.blockedPaint == 7 && g.profile.chosen.finish == 2);
        finger(g, 0, 0, Act::Rotate);
        auto p = center(g, Act::Rotate);
        g.touch(2, 0, p.x - 112, p.z + 47);
        g.touch(1, 0, p.x - 112, p.z + 47);
        assert(g.spin > 1);
        tap(g, Act::Back, 1);
        assert(g.page == Page::Home);
        // El altavoz de la portada silencia música y efectos, y los devuelve juntos.
        {
            auto& u = g.profile;
            Mixer mix;
            vector<int16_t> out(2400);
            auto level = [&]() {
                long sum = 0;
                for (int n = 0; n < 40; n++) {
                    mix.sync(g);
                    mix.produce(out.data(), int(out.size()));
                    for (auto v : out)
                        sum += abs(v);
                }
                return sum;
            };
            assert(u.sound && u.music && level() > 0);
            tap(g, Act::Mute);
            assert(!u.sound && !u.music && g.dirty);
            level();
            assert(level() == 0);
            tap(g, Act::Mute);
            assert(u.sound && u.music);
            // Quien juega sin efectos o sin música recupera justo lo que tenía.
            u.sound = false;
            tap(g, Act::Mute);
            assert(!u.sound && !u.music);
            tap(g, Act::Mute);
            assert(!u.sound && u.music);
            u.sound = true;
            u.music = false;
            tap(g, Act::Mute);
            tap(g, Act::Mute);
            assert(u.sound && !u.music);
            // También si la aplicación se cierra en silencio y se vuelve a abrir.
            tap(g, Act::Mute);
            const auto kept = u.save();
            Profile again;
            assert(again.load(kept) && !again.sound && !again.music && again.save() == kept);
            u = again;
            tap(g, Act::Mute);
            assert(u.sound && !u.music);
            u.music = true;
        }
        tap(g, Act::Records);
        checkButtons(g);
        assert(!g.back());
        tap(g, Act::Options);
        checkButtons(g);
        tap(g, Act::Aid, 1);
        for (auto a : {Act::Automatic, Act::Music, Act::Sound, Act::Ghost})
            tap(g, a);
        auto& user = g.profile;
        assert(!user.automatic && !user.sound && !user.music && !user.ghost && user.aid == 1);
        auto save = user.save();
        Profile read;
        assert(read.load(save) && read.save() == save);
        tap(g, Act::Back);
        tap(g, Act::Play);
        checkButtons(g);
        tap(g, Act::PickMode, 0);
        checkButtons(g);
        for (int i = 0; i < 8; i++) {
            tap(g, Act::Track, i);
            assert(user.route == i && g.preview.id == i);
        }
        tap(g, Act::Level, 2);
        tap(g, Act::Garage);
        tap(g, Act::Back);
        assert(g.page == Page::Pick);
        tap(g, Act::Start);
        assert(g.page == Page::Learn && g.lesson == 0);
        for (int j = 0; j < 3; j++) {
            assert(g.lesson == j);
            checkButtons(g);
            tap(g, Act::Next);
        }
        assert(!user.tutorial && g.page == Page::Intro && g.race.level == 2 && g.race.track.id == 7);
        checkButtons(g);
        waitFor(g, introDuration + .1f);
        assert(g.page == Page::Running && g.race.start > 3 && !g.race.timer);
        checkButtons(g);
        auto& r = g.race;
        auto& k = r.k[0];
        assert(k.car == 5 && k.driver == 7 && k.paint == 2);
        waitFor(g, 4);
        assert(!k.speed && !r.start);
        finger(g, 0, 0, Act::Gas);
        waitFor(g, 2);
        assert(k.speed > 10);
        // En la recta de salida el derrape no carga turbo, ni tampoco a contramano en una curva.
        finger(g, 1, 0, Act::Left);
        finger(g, 0, 2, Act::Drift);
        assert(g.control().turn < 0 && g.control().drift && g.control().gas);
        assert(fabsf(r.track.curvature(k.s + 4, 17)) < driftCurve);
        waitFor(g, .56f);
        assert(k.drift == 0 && !k.boost);
        // Girando hacia una curva a izquierdas sí se carga.
        float bendAt = -1;
        for (float at = 60; at < r.track.length - 60 && bendAt < 0; at += 1) {
            bool left = true;
            for (float ahead = 0; ahead <= 24; ahead += 4)
                left = left && r.track.curvature(at + ahead + 4, 17) * g.control().turn > 2.2f * driftCurve;
            if (left)
                bendAt = at;
        }
        assert(bendAt > 0);
        k.s = bendAt;
        k.d = 0;
        k.yaw = 0;
        finger(g, 1, 2, Act::Right);
        waitFor(g, .3f);
        assert(k.drift == 0);
        k.s = bendAt;
        k.d = 0;
        k.yaw = 0;
        finger(g, 1, 2, Act::Left);
        // Con los giros a ciegas de antes apenas carga.
        k.stray = 1.5f;
        waitFor(g, .56f);
        assert(k.drift > 0 && k.drift < .2f);
        k.s = bendAt;
        k.d = k.yaw = k.drift = k.stray = 0;
        // Hasta girar bien a los dos lados carga a la mitad.
        k.sides = 0;
        waitFor(g, .56f);
        assert(k.drift > .2f && k.drift < .46f);
        k.s = bendAt;
        k.d = k.yaw = k.drift = 0;
        k.sides = 3;
        waitFor(g, .56f);
        assert(k.drift > .46f);
        finger(g, 1, 2, Act::Right);
        finger(g, 0, 1, Act::Drift);
        assert(g.control().turn > 0 && !g.control().drift);
        g.step(tick);
        assert(k.boost > .6f);
        finger(g, 0, 0, Act::Brake);
        g.step(.1f);
        assert(!k.boost);
        g.touch(3, 0, 0, 0);
        assert(!g.control().turn && !g.control().brake && !g.control().gas);
        g.touch(0, -1, NAN, INFINITY);
        g.touch(0, 32, NAN, INFINITY);
        g.touch(0, 11, NAN, INFINITY);
        k.item = Shield;
        k.take = .23f;
        k.spin = 0;
        tap(g, Act::Use);
        g.step(.02f);
        assert(k.item == Shield && g.useTap);
        waitFor(g, .3f);
        assert(k.shield > 6 && !k.item);
        // Tampoco se pierde el toque dado durante un trompo.
        k.shield = 0;
        k.item = Shield;
        k.take = 0;
        k.spin = .3f;
        tap(g, Act::Use);
        g.step(.02f);
        assert(k.item == Shield && g.useTap && !k.shield);
        waitFor(g, .4f);
        assert(k.shield > 6 && !k.item);
        finger(g, 1, 0, Act::Right);
        tap(g, Act::Pause);
        assert(g.page == Page::Pause && !g.control().turn);
        float timer = r.timer;
        waitFor(g, 3);
        assert(r.timer == timer);
        checkButtons(g);
        tap(g, Act::Options);
        tap(g, Act::Automatic);
        tap(g, Act::Aid, 2);
        tap(g, Act::Back);
        assert(g.page == Page::Pause && r.aid == 2);
        // Al cambiar la ayuda, una flecha anulada vuelve a funcionar.
        k.pin = pinLimit + pinHold;
        k.stuck = true;
        tap(g, Act::Options);
        tap(g, Act::Aid, 0);
        assert(!k.stuck && k.pin == 0);
        tap(g, Act::Aid, 2);
        tap(g, Act::Back);
        tap(g, Act::Recover);
        checkButtons(g);
        assert(!k.d && g.resumeTime > 1);
        waitFor(g, 2);
        assert(g.page == Page::Running && r.timer > timer);
        assert(!g.back() && g.page == Page::Pause);
        // Reiniciar una carrera empezada pide confirmación. Dos toques seguidos no la dan.
        waitFor(g, 5);
        g.pause();
        const float before = r.timer;
        assert(before > 0);
        V again = center(g, Act::Reset);
        for (float dz = -42; dz <= 42; dz += 4) {
            for (int n = 0; n < 2; n++)
                for (int state : {0, 1})
                    g.touch(state, 3, again.x, again.z + dz);
            assert(r.timer == before && (g.page == Page::Pause || g.page == Page::Retire));
            if (g.page == Page::Retire)
                tap(g, Act::Back);
        }
        tap(g, Act::Reset);
        assert(g.page == Page::Retire && g.resetting);
        checkButtons(g);
        tap(g, Act::Confirm);
        assert(r.timer == 0 && r.start > 3 && g.page == Page::Running && !g.resetting);
        // Antes de la salida no hay nada que perder y reinicia sin preguntar.
        g.pause();
        tap(g, Act::Reset);
        assert(r.timer == 0 && g.page == Page::Running);
        g.pause();
        tap(g, Act::Retire);
        checkButtons(g);
        tap(g, Act::Back);
        assert(g.page == Page::Pause);
        // Dos toques seguidos sobre «Salir» no confirman la salida.
        V exit = center(g, Act::Retire);
        for (float dz = -42; dz <= 42; dz += 4) {
            for (int n = 0; n < 2; n++)
                for (int state : {0, 1})
                    g.touch(state, 3, exit.x, exit.z + dz);
            assert(g.page == Page::Pause || g.page == Page::Retire);
            if (g.page == Page::Retire)
                tap(g, Act::Back);
        }
        assert(g.page == Page::Pause);
        tap(g, Act::Retire);
        tap(g, Act::Confirm);
        // De una carrera suelta se sale a los circuitos; de una copa, a la portada.
        assert(g.page == Page::Pick && g.preview.id == g.race.track.id);
        // El garaje abierto desde ahí conserva el escenario ya cargado.
        const int scene = g.targetScene();
        tap(g, Act::Garage);
        assert(g.page == Page::Garage && g.targetScene() == scene);
        tap(g, Act::Back);
        assert(g.page == Page::Pick);
        tap(g, Act::Back);
        tap(g, Act::Back);
        assert(g.page == Page::Home);
        tap(g, Act::Learn);
        tap(g, Act::Skip);
        assert(g.page == Page::Home);
    }
    puts("Siete formatos, márgenes seguros, 48 combinaciones, multitáctil, derrape, manual, pausa y vuelta "
         "al menú comprobados.");
}

void cupsAndMedals() {
    Profile saved;
    saved.tutorial = false;
    saved.skill = 0;
    saved.chosen = {7, 2, 2};
    for (int round = 0; round < 4; round++)
        for (int cup = 0; cup < 2; ++cup) {
            Game g;
            g.init(saved.save());
            tap(g, Act::Play);
            tap(g, Act::PickMode, int(Mode::Cup));
            tap(g, Act::Cup, cup);
            checkButtons(g);
            auto& series = g.profile.cup[cup];
            assert(series.next == round);
            if (!round)
                tap(g, Act::Start);
            else {
                tap(g, Act::Garage);
                tap(g, Act::Choose, 1);
                tap(g, Act::Model, 3);
                tap(g, Act::Back);
                tap(g, Act::Level, 2);
                tap(g, Act::Start);
                assert(g.page == Page::Replace);
                checkButtons(g);
                // Con teclas, cancelar el borrado deja el foco en «Continuar», no en salir.
                g.keyFocus = true;
                g.focusAct = Act::Back;
                g.focusValue = 0;
                g.layout();
                g.key(Key::Accept, true);
                g.key(Key::Accept, false);
                assert(g.page == Page::Cups && g.focusAct == Act::ResumeCup);
                g.keyFocus = false;
                tap(g, Act::ResumeCup);
            }
            assert(g.page == Page::Intro && g.race.level == 0 && g.race.track.id == cup * 4 + round);
            tap(g, Act::Grid);
            assert(g.race.k[0].driver == 7 && g.race.k[0].car == 2 && g.race.k[0].paint == 2);
            if (round == 2) {
                waitFor(g, 6);
                g.pause();
                tap(g, Act::Retire);
                tap(g, Act::Confirm);
                assert(series.next == round && g.page == Page::Home);
                tap(g, Act::Play);
                tap(g, Act::PickMode, int(Mode::Cup));
                tap(g, Act::ResumeCup);
                tap(g, Act::Grid);
            }
            driveFinish(g);
            checkButtons(g);
            assert(series.next == round + 1);
            assert(std::accumulate(series.scores.begin(), series.scores.end(), 0) == 58 * (round + 1));
            assert(std::accumulate(series.first.begin(), series.first.end(), 0) == round + 1);
            assert(series.last[7] == g.race.position() &&
                   g.profile.podium[4 * cup + round] == g.race.position());
            // La copa terminada no deja salir sin enseñar el resultado final.
            assert(!g.cupSeen);
            if (round == 3) {
                for (auto& b : g.buttons)
                    assert(b.act != Act::Menu);
                assert(!g.back());
            } else
                tap(g, Act::Places);
            checkButtons(g);
            assert(g.page == Page::Standings);
            // Y celebra la copa y no la última carrera.
            if (round == 3) {
                auto copy = series.scores;
                for (bool win : {false, true}) {
                    series.scores.fill(20);
                    series.scores[series.entrant.driver] = win ? 60 : 0;
                    assert(series.place() == (win ? 1 : pilots) && g.triumph() == win);
                }
                series.scores = copy;
            }
            // Un doble toque, o «aceptar» dos veces, no se salta la clasificación.
            tap(g, Act::Back);
            tap(g, Act::Places);
            finger(g, 9, 0, Act::NextRound);
            finger(g, 9, 1, Act::NextRound);
            g.key(Key::Accept, true);
            g.key(Key::Accept, false);
            assert(g.page == Page::Standings);
            waitFor(g, doubleGuard + .05f);
            assert(!g.still);
            // Volver a la meta desde los puntos no rearma la guarda de los resultados.
            tap(g, Act::Back);
            assert(g.page == Page::Finish);
            tap(g, Act::Places);
            assert(g.page == Page::Standings);
            assert(saved.load(g.profile.save()));
            tap(g, Act::NextRound);
            if (round == 3) {
                assert(saved.cup[cup].next == 0);
                assert(g.page == Page::Home && saved.trophies[cup][0] == 1);
            } else
                assert(g.page == Page::Intro && g.race.track.id == 4 * cup + round + 1);
        }
    assert(saved.unlocked(4) && saved.unlocked(6) && saved.unlocked(7) && !saved.unlocked(5));
    Cup tie;
    tie.scores = {13, 21, 21, 21, 9, 7, 5, 3};
    tie.first = {0, 0, 1, 1, 0, 0, 0, 0};
    tie.last = {8, 1, 4, 3, 7, 6, 5, 2};
    auto ids = tie.standings();
    assert(ids[0] == 3 && ids[1] == 2 && ids[2] == 1);
    puts("Dos copas completas alternadas con cierres, puntos, desempates, trofeos, pinturas y reanudación "
         "comprobados.");
}
void ghostsAndData() {
    Profile saved;
    saved.tutorial = false;
    for (int id = 0; id < tracks; id++) {
        Game g;
        g.init(saved.save());
        tap(g, Act::Garage);
        tap(g, Act::Choose, id);
        tap(g, Act::Model, id % 6);
        tap(g, Act::Back);
        tap(g, Act::Play);
        tap(g, Act::PickMode, int(Mode::Clock));
        tap(g, Act::Track, id);
        tap(g, Act::Start);
        tap(g, Act::Grid);
        assert(g.race.count == 1 && g.previousBest == 0 && !g.find(Act::Use));
        checkButtons(g);
        reachFinish(g);
        checkButtons(g);
        assert(g.record && g.newPaint == (id ? -1 : 5) && g.profile.wins == 0);
        auto& current = g.profile.best[id];
        assert(!g.race.k[0].item && g.race.oil.empty() && g.race.shots.empty());
        auto bytes = g.profile.save();
        assert(saved.load(bytes));
        auto& loaded = saved.best[id];
        assert(fabsf(loaded.time - current.time) < .001f && loaded.driver == id && loaded.car == id % 6);
        assert(loaded.data.size() > 970 && loaded.data.size() == current.data.size());
        for (float t = 0; t < loaded.time; t += .037f) {
            auto a = current.get(t), b = loaded.get(t);
            assert(fabsf(a.s - b.s) < .011f && fabsf(a.d - b.d) < .011f && fabsf(a.h - b.h) < .02f &&
                   fabsf(a.yaw - b.yaw) < .002f);
        }
        assert(loaded.get(-1).s == 0 && loaded.get(2000).s >= 3 * g.race.track.length - .011f);
        // «Circuitos» lleva de la meta a la selección sin pasar por la portada.
        tap(g, Act::Circuits);
        assert(g.page == Page::Pick && g.mode == Mode::Clock && g.profile.route == id);
        checkButtons(g);
        finger(g, 9, 0, Act::Start);
        finger(g, 9, 1, Act::Start);
        assert(g.page == Page::Pick);
        tap(g, Act::Start);
        waitFor(g, introDuration + .2f);
        assert(g.page == Page::Running && g.race.track.id == id);
        assert(g.previousBest == loaded.time || fabsf(g.previousBest - loaded.time) < .001f);
        finger(g, 0, 0, Act::Brake);
        waitFor(g, 4);
        finger(g, 0, 1, Act::Brake);
        g.sounds.clear();
        reachFinish(g);
        assert(!g.record && current.time < g.race.finishTime);
        // La fanfarria de victoria queda para quien bate su marca.
        bool done = false;
        for (auto e : g.sounds) {
            assert(e.sound != Sound::Win);
            done = done || e.sound == Sound::Done;
        }
        assert(done);
    }
    auto bytes = saved.save();
    Profile p;
    assert(p.load(bytes));
    for (auto at : {size_t(0), size_t(4), size_t(18), bytes.size() / 2, bytes.size() - 1}) {
        auto bad = bytes;
        bad[at] ^= 127;
        assert(!p.load(bad));
        bad.resize(at);
        assert(!p.load(bad));
    }
    auto corrupted = bytes;
    corrupted[4] = 8;
    auto crc = crc32(0, corrupted.data(), corrupted.size() - 4);
    for (int j = 0; j < 4; j++)
        corrupted[corrupted.size() - 4 + j] = (crc >> (j * 8)) & 255;
    assert(!p.load(corrupted));
    assert(!p.load(vector<uint8_t>(1300001)));
    assert(p.best[7].time == saved.best[7].time && p.chosen.driver == 7);
    // El perfil sin trazadas y el fichero de fantasmas reconstruyen juntos el mismo perfil.
    const auto lean = saved.save(false), runs = saved.ghosts();
    assert(lean.size() < 400 && runs.size() + lean.size() < bytes.size() + 64);
    Profile split;
    assert(split.load(lean) && split.best[3].time == saved.best[3].time && !split.best[3].ready());
    assert(split.save(false) == lean && split.attach(runs) && split.save() == bytes);
    // Una trazada grabada con otro tiempo no se adjunta a un récord distinto.
    Profile other;
    assert(other.load(lean));
    other.best[2].time += .5f;
    assert(other.attach(runs) && !other.best[2].ready() && other.best[1].ready());
    // Un fichero de trazadas dañado se descarta entero y los tiempos siguen ahí.
    for (auto at : {size_t(0), size_t(5), runs.size() / 2, runs.size() - 1}) {
        Profile q;
        assert(q.load(lean));
        auto bad = runs;
        bad[at] ^= 127;
        assert(!q.attach(bad));
        bad.resize(at);
        assert(!q.attach(bad) && !q.attach(bytes) && !q.best[0].ready() && q.best[0].time > 0);
    }
    {
        // Un perfil de una versión anterior, con las trazadas dentro, las lleva a su fichero.
        Game old;
        old.init(bytes);
        assert(old.ghostsDirty && old.dirty && old.profile.best[5].ready());
        Game fresh;
        fresh.init(lean, runs);
        assert(!fresh.ghostsDirty && !fresh.dirty && fresh.profile.save() == bytes);
        // Sin el fichero quedan las marcas. Se corre sin fantasma y batirlas graba uno nuevo.
        Game bare;
        bare.init(lean);
        assert(!bare.ghostsDirty && !bare.profile.best[0].ready());
        tap(bare, Act::Play);
        tap(bare, Act::PickMode, int(Mode::Clock));
        tap(bare, Act::Track, 0);
        tap(bare, Act::Start);
        tap(bare, Act::Grid);
        assert(bare.previousBest == saved.best[0].time);
        waitFor(bare, 8);
        bare.draw();
        assert(bare.page == Page::Running && bare.ghost.vertices.empty());
        bare.profile.best[0].time = 1700;
        reachFinish(bare);
        assert(bare.record && bare.ghostsDirty && bare.profile.best[0].ready());
    }
    printf("8 contrarrelojes con fantasma y 8 repeticiones más lentas, %zu bytes: %zu del perfil y %zu de "
           "las trazadas. Guardados dañados rechazados.\n",
           bytes.size(), lean.size(), runs.size());
}
// Una misma meta puede desbloquear dos pinturas: la meta las recuerda todas, no solo la última.
void twoPaints() {
    Game g;
    g.init();
    g.profile.tutorial = false;
    // Con una victoria y un podio en la otra copa, ganar esta da a la vez Oro y Aurora.
    g.profile.wins = 1;
    g.profile.trophies[0][0] = 2;
    tap(g, Act::Play);
    tap(g, Act::PickMode, int(Mode::Cup));
    tap(g, Act::Cup, 1);
    tap(g, Act::Start);
    auto& c = g.profile.cup[1];
    c.next = 3;
    c.scores[c.entrant.driver] = 100;
    assert(g.profile.unlocked(4) && !g.profile.unlocked(6) && !g.profile.unlocked(7));
    tap(g, Act::Grid);
    assert(g.newPaints == 0 && g.newPaint == -1);
    reachFinish(g);
    assert(g.profile.unlocked(6) && g.profile.unlocked(7));
    assert(g.newPaints == (1u << 6 | 1u << 7) && g.newPaint == 7);
    g.layout();
    checkButtons(g);
    // Una sola pintura deja un solo bit: el primer récord de contrarreloj da Perla.
    Game one;
    one.init();
    one.profile.tutorial = false;
    tap(one, Act::Play);
    tap(one, Act::PickMode, int(Mode::Clock));
    tap(one, Act::Track, 0);
    tap(one, Act::Start);
    tap(one, Act::Grid);
    reachFinish(one);
    assert(one.newPaints == 1u << 5 && one.newPaint == 5);
    // La carrera siguiente empieza sin pinturas pendientes de anunciar.
    one.begin(false);
    assert(one.newPaints == 0 && one.newPaint == -1);
    // Ajustes recuerda la última fila tocada para explicarla al pie y la olvida al volver a entrar.
    Game s;
    s.init();
    tap(s, Act::Options);
    assert(s.settingsRow == Act::Nil);
    const auto before = s.profile.save();
    tap(s, Act::Mirror);
    assert(s.settingsRow == Act::Mirror && s.profile.mirror);
    tap(s, Act::Mirror);
    tap(s, Act::Ghost);
    assert(s.settingsRow == Act::Ghost && !s.profile.ghost);
    tap(s, Act::Ghost);
    assert(s.profile.save() == before);
    tap(s, Act::Back);
    tap(s, Act::Options);
    assert(s.settingsRow == Act::Nil);
    puts("Dos pinturas desbloqueadas en la misma meta y fila de ajustes explicada comprobadas.");
}
void cupPreselection() {
    // Con una copa a medias y la otra elegida, Campeonato se abre en la que se puede continuar.
    Profile saved;
    saved.tutorial = false;
    saved.cup[1].next = 2;
    Game g;
    g.init(saved.save());
    assert(g.cupId == 0 && g.profile.cup[1].next == 2);
    tap(g, Act::Play);
    tap(g, Act::PickMode, int(Mode::Cup));
    assert(g.cupId == 1 && g.profile.route == 6 && g.find(Act::ResumeCup));
    checkButtons(g);
    // La otra se sigue pudiendo elegir para empezarla.
    tap(g, Act::Cup, 0);
    assert(g.cupId == 0 && g.profile.route == 0 && !g.find(Act::ResumeCup));
    // Si la elegida también está a medias, se respeta.
    g.profile.cup[0].next = 1;
    tap(g, Act::Back);
    tap(g, Act::PickMode, int(Mode::Cup));
    assert(g.cupId == 0 && g.profile.route == 1 && g.find(Act::ResumeCup));
    // Sin copas a medias no cambia nada: una terminada no cuenta.
    g.profile.cup[0].next = 0;
    g.profile.cup[1].next = 4;
    tap(g, Act::Back);
    tap(g, Act::PickMode, int(Mode::Cup));
    assert(g.cupId == 0 && g.profile.route == 0 && !g.find(Act::ResumeCup));
    puts("Preselección de la copa a medias comprobada.");
}
void tutorialBack() {
    // Atrás en el tutorial retrocede un paso y, desde el primero, vuelve a la selección
    // sin darlo por visto ni empezar la carrera. «Saltar» sigue arrancando.
    for (int cup = 0; cup < 2; cup++) {
        Game g;
        g.init();
        g.resize({1280, 720});
        assert(g.profile.tutorial);
        tap(g, Act::Play);
        tap(g, Act::PickMode, int(cup ? Mode::Cup : Mode::Quick));
        const Page from = cup ? Page::Cups : Page::Pick;
        assert(g.page == from);
        tap(g, Act::Start);
        assert(g.page == Page::Learn && g.lesson == 0);
        tap(g, Act::Next);
        tap(g, Act::Next);
        assert(g.lesson == 2);
        // El último paso ofrece «Anterior» en lugar de «Saltar».
        for (auto& b : g.buttons)
            assert(b.act != Act::Skip);
        checkButtons(g);
        tap(g, Act::Back);
        assert(g.page == Page::Learn && g.lesson == 1);
        tap(g, Act::Next);
        assert(!g.back() && g.page == Page::Learn && g.lesson == 1);
        g.key(Key::Cancel, true);
        g.key(Key::Cancel, false);
        assert(g.page == Page::Learn && g.lesson == 0);
        checkButtons(g);
        assert(!g.back() && g.page == from && g.profile.tutorial);
        checkButtons(g);
        // Al volver a entrar empieza por el primer paso y se puede saltar.
        tap(g, Act::Start);
        assert(g.page == Page::Learn && g.lesson == 0 && g.profile.tutorial);
        tap(g, Act::Skip);
        assert(g.page == Page::Intro && !g.profile.tutorial);
    }
    // Desde la portada vuelve a la portada, también sin darlo por visto.
    Game g;
    g.init();
    g.resize({1280, 720});
    tap(g, Act::Learn);
    tap(g, Act::Next);
    assert(!g.back() && g.page == Page::Learn && g.lesson == 0);
    assert(!g.back() && g.page == Page::Home && g.profile.tutorial);
    assert(g.back());
    puts("Atrás en el tutorial comprobado.");
}
void audioTest() {
    Mixer mix;
    Game g;
    g.init();
    array<int16_t, 12000> pcm;
    auto render = [&]() {
        mix.sync(g);
        mix.produce(pcm.data(), pcm.size());
        int peak = 0;
        for (auto v : pcm)
            peak = std::max(peak, std::abs(int(v)));
        return peak;
    };
    assert(render() > 500);
    g.profile.sound = g.profile.music = false;
    assert(render() == 0);
    g.profile.sound = true;
    for (int j = 0; j < int(Sound::Count); j++) {
        mix.silence();
        g.effect(Sound(j));
        assert(render() > 300);
    }
    std::set<unsigned long> tunes;
    g.profile.sound = false;
    g.profile.music = true;
    for (int i = 0; i < 8; i++) {
        mix.silence();
        g.select(i);
        g.begin(false);
        assert(render() > 500);
        tunes.insert(crc32(0, reinterpret_cast<uint8_t*>(pcm.data()), sizeof(pcm)));
    }
    assert(tunes.size() == 8);
    // El motor se apaga en unos milisegundos al pausar, sin un salto que chasquee.
    {
        Game drive;
        drive.init();
        drive.profile.music = false;
        drive.begin(false);
        drive.change(Page::Running);
        drive.race.start = 0;
        drive.race.k[0].speed = 26;
        Mixer engine;
        std::vector<int16_t> run(4800), tail(960);
        drive.sounds.clear();
        engine.sync(drive);
        engine.produce(run.data(), int(run.size()));
        int usual = 0, peak = 0;
        for (size_t j = run.size() / 2; j < run.size(); j++) {
            usual = std::max(usual, std::abs(run[j] - run[j - 1]));
            peak = std::max(peak, std::abs(int(run[j])));
        }
        drive.pause();
        drive.sounds.clear();
        engine.sync(drive);
        engine.produce(tail.data(), int(tail.size()));
        int jump = std::abs(tail[0] - run.back());
        for (size_t j = 1; j < tail.size(); j++)
            jump = std::max(jump, std::abs(tail[j] - tail[j - 1]));
        assert(peak > 300 && jump <= usual * 3 / 2 && tail.back() == 0);
    }
    // Quedarse todo en silencio, como con el altavoz de la portada, tampoco corta en seco.
    {
        Game home;
        home.init();
        Mixer song;
        std::vector<int16_t> run(9600), tail(960);
        song.sync(home);
        song.produce(run.data(), int(run.size()));
        int usual = 0;
        for (size_t j = run.size() / 2; j < run.size(); j++)
            usual = std::max(usual, std::abs(run[j] - run[j - 1]));
        home.profile.music = home.profile.sound = false;
        song.sync(home);
        song.produce(tail.data(), int(tail.size()));
        int jump = std::abs(tail[0] - run.back());
        for (size_t j = 1; j < tail.size(); j++)
            jump = std::max(jump, std::abs(tail[j] - tail[j - 1]));
        assert(usual > 50 && jump <= usual * 3 / 2 && tail.back() == 0);
    }
    // Si el jugador ya escuchaba otra música, la del juego calla sin tocar sus ajustes. Los
    // efectos siguen, y apagarla y encenderla la recupera.
    mix.silence();
    mix.yield(true);
    render();
    assert(render() == 0 && g.profile.music);
    // Al volver a abrir el juego se mira otra vez: si ya no suena nada, vuelve.
    mix.yield(false);
    assert(render() > 500);
    mix.yield(true);
    render();
    // Sin nada que mezclar la salida puede detenerse, aunque los efectos estén encendidos.
    g.profile.sound = true;
    for (int j = 0; j < 60 && !mix.muted(); j++)
        render();
    assert(mix.muted());
    g.effect(Sound::Click);
    mix.sync(g);
    assert(!mix.muted());
    assert(render() > 300);
    g.profile.sound = false;
    g.profile.music = false;
    render();
    g.profile.music = true;
    assert(render() > 500);
    // La ha pedido a mano con la otra sonando: al volver al juego se respeta. Cuando la otra
    // termina, la regla vuelve a empezar.
    mix.yield(true);
    assert(render() > 500);
    mix.yield(false);
    mix.yield(true);
    render();
    assert(render() == 0);
    mix.yield(false);
    render();
    g.profile.sound = true;
    for (int j = 0; j < 200; j++)
        g.effect(Sound::Hit, 8);
    assert(render() > 500);
    puts("Música de las ocho zonas, efectos del mezclador, saturación y silencio comprobados.");
}
} // namespace
int main() {
    setbuf(stdout, nullptr);
    itemRules();
    manualSteering();
    carBalance();
    interfaceTests();
    smoothDrawing();
    edgeTouches();
    leftHanded();
    finishTaps();
    besides();
    restingFingers();
    fairness();
    contacts();
    focusRows();
    twoPaints();
    cupPreselection();
    tutorialBack();
    solids();
    ladder();
    guard();
    cadence();
    keyboard();
    cupsAndMedals();
    ghostsAndData();
    audioTest();
    raceMatrix();
    puts("Pruebas del motor superadas.");
}
