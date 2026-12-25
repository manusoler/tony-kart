#include "conducir.h"
#include "audio.h"
#include "egl.h"
#include <cstdio>
#include <fstream>

using namespace prueba;
namespace {
constexpr int fps = 30;
static_assert(Mixer::rate % fps == 0);
constexpr int block = Mixer::rate / fps;
struct Film {
    DisplayTest display{1280, 720, 4};
    Game g;
    Render renderer;
    Mixer audio;
    Hands hands;
    vector<int16_t> track;
    int frames = 0, lastCut = 0;
    bool complete = false, drawVideo = true;
    vector<std::pair<int, string>> chapters;
    Film(bool full, bool draw) : complete(full), drawVideo(draw) {
        g.init();
        assert(g.initGraphics(renderer));
        track.reserve(Mixer::rate * 155);
    }
    void chapter(const string& title) {
        if (chapters.empty() || chapters.back().second != title)
            chapters.emplace_back(frames, title);
    }
    void cut(const char* label) {
        fprintf(stderr, "%6.2f s  %s\n", frames / float(fps), label);
        if (frames > lastCut) {
            for (int j = 0; j < std::min(int(track.size()), block * 4); j++)
                track[track.size() - 1 - j] =
                    int16_t(track[track.size() - 1 - j] * sat(j / float(block * 4)));
        }
        lastCut = frames;
        audio.silence();
        g.sounds.clear();
    }
    void frame(bool save = true) {
        hands.drive(g);
        g.step(1.f / fps);
        if (!save) {
            g.sounds.clear();
            return;
        }
        if (g.page == Page::Finish)
            chapter("Clasificación");
        else if (complete && g.page == Page::Running && !g.race.start)
            chapter("Vuelta " + number(g.race.k[0].lap + 1));
        if (drawVideo) {
            display.bind();
            g.frame(renderer);
            display.capture(nullptr);
        }
        audio.sync(g);
        array<int16_t, block> buf;
        audio.produce(buf.data(), block);
        int start = (frames - lastCut) * block;
        for (int i = 0; i < block; i++)
            track.push_back(int16_t(buf[i] * sat((start + i) / float(3 * block))));
        if (++frames % (fps * 10) == 0)
            fprintf(stderr, "Fotograma %d, pantalla %d, vuelta %d a %.0f m\n", frames, int(g.page),
                    std::min(laps, g.race.k[0].lap + 1), g.race.k[0].s);
    }
    void wait(float s, bool save = true) {
        for (int i = 0; i < int(roundf(fps * s)); i++)
            frame(save);
    }
    void click(Act a, int value = 0) {
        finger(g, 9, 0, a, value);
        wait(.133f);
        finger(g, 9, 1, a, value);
    }
    void advance(float to, bool save = true) {
        for (int i = 0; i < fps * 220 && g.page == Page::Running && g.race.k[0].s < to; i++)
            frame(save);
        assert(g.race.k[0].s >= to || g.page == Page::Finish);
    }
    void opening() {
        chapter("Portada y garaje");
        cut("Portada");
        wait(2.37f);
        click(Act::Garage);
        wait(.51f);
        click(Act::Choose, 7);
        click(Act::Model, 2);
        wait(1.47f);
        V p = center(g, Act::Rotate);
        finger(g, 0, 0, Act::Rotate);
        for (int j = 1; j <= 33; j++) {
            g.touch(2, 0, p.x + 206 - 412 * smooth(j / 33.f), p.z);
            frame();
        }
        finger(g, 0, 1, Act::Rotate);
        wait(.28f);
        click(Act::Choose, 6);
        click(Act::Model, 1);
        wait(1.24f);
        click(Act::Back, 1);
        wait(.55f);
        click(Act::Play);
        wait(1.f);
        click(Act::PickMode, 0);
        wait(.4f);
        click(Act::Level, 0);
        wait(1.12f);
    }
    void quick(int id, int pilot, int model) {
        if (!id && !complete)
            opening();
        else {
            if (g.page == Page::Running) {
                g.pause();
                tap(g, Act::Retire);
                tap(g, Act::Confirm);
                // La salida lleva a los circuitos: dos pasos atrás hasta la portada.
                tap(g, Act::Back);
                tap(g, Act::Back);
            }
            if (g.page == Page::Finish)
                tap(g, Act::Menu);
            assert(g.page == Page::Home);
            tap(g, Act::Garage);
            tap(g, Act::Choose, pilot);
            tap(g, Act::Model, model);
            tap(g, Act::Back, 1);
            tap(g, Act::Play);
            tap(g, Act::PickMode, int(Mode::Quick));
            tap(g, Act::Track, id);
            tap(g, Act::Level, 0);
        }
        tap(g, Act::Start);
        if (g.page == Page::Learn)
            tap(g, Act::Skip);
        assert(g.page == Page::Intro);
        hands = {};
        chapter(complete ? "El Zapillo · Parrilla de salida"
                         : string(routes[id].name) + " · " + routes[id].zone);
        if (!id && !complete) {
            // Del selector a la panorámica sin cortes de audio.
            wait(2.14f);
            click(Act::Grid);
        } else {
            cut(routes[id].name);
            if (complete)
                wait(3.76f);
            else {
                wait(2.03f);
                tap(g, Act::Grid);
            }
        }
        assert(g.page == Page::Running);
        assert(g.race.k[0].driver == pilot && g.race.k[0].car == model);
    }
    void trailer() {
        quick(0, 6, 1);
        advance(330);
        constexpr int heroes[] = {6, 1, 2, 3, 4, 5, 0, 7};
        constexpr int models[] = {1, 0, 2, 3, 4, 5, 0, 2};
        constexpr int points[] = {0, 1, 76, 3, 465, 9, 1, 184};
        for (int id = 1; id < 8; id++) {
            quick(id, heroes[id], models[id]);
            advance(points[id], false);
            cut(routes[id].zone);
            wait(id == 3 || id == 7 ? 5.5f : 4.22f);
        }
        advance(g.race.track.length * 3 - 126, false);
        cut("Últimos metros");
        advance(5000);
        assert(g.page == Page::Finish);
        wait(3.67f);
        click(Act::Menu);
        wait(2.08f);
    }
    void race() {
        quick(0, 6, 1);
        advance(5000);
        assert(g.page == Page::Finish);
        fprintf(stderr, "Tiempo %.3f, posición %d\n", g.race.finishTime, g.race.position());
        wait(4.41f);
    }
    void finish(const char* path, const char* metadata) {
        cut("Fin de grabación");
        assert(track.size() == size_t(frames) * block);
        assert(chapters.size() == size_t(complete ? laps + 2 : tracks + 2));
        std::ofstream out(metadata);
        out << ";FFMETADATA1\ntitle=Tony Kart · Almería · "
            << (complete ? "Carrera de El Zapillo" : "Los ocho circuitos") << "\n";
        for (size_t j = 0; j < chapters.size(); ++j) {
            int end = j + 1 == chapters.size() ? frames : chapters[j + 1].first;
            out << "[CHAPTER]\nTIMEBASE=1/" << fps << "\nSTART=" << chapters[j].first << "\nEND=" << end
                << "\ntitle=" << chapters[j].second << "\n";
        }
        out.close();
        if (!out)
            abort();
        FILE* file = fopen(path, "wb");
        if (!file || fwrite(track.data(), sizeof(int16_t), track.size(), file) != track.size() ||
            fclose(file) != 0)
            abort();
    }
};
} // namespace
int main(int argc, char** argv) {
    if (argc != 4 && !(argc == 5 && string(argv[4]) == "--sin-imagen"))
        return 2;
    bool full = string(argv[1]) == "carrera";
    Film movie(full, argc == 4);
    if (full)
        movie.race();
    else
        movie.trailer();
    movie.finish(argv[2], argv[3]);
}
