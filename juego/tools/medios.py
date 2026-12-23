#!/usr/bin/env python3
"""Comprueba la lectura completa de la guía y los dos vídeos de la entrega local."""
import csv
import json
from pathlib import Path
import re
from subprocess import PIPE, run

root = Path(__file__).resolve().parents[2]


def invoke(*args):
    return run(args, cwd=root, check=True, stdout=PIPE, stderr=PIPE)


def check_pdf():
    gs = ("gs", "-q", "-dSAFER", "-dBATCH", "-dNOPAUSE", "-dPDFSTOPONERROR")
    manual = "Guia-Tony-Kart.pdf"
    invoke(*gs, "-sDEVICE=nullpage", manual)
    result = invoke(*gs, "-sDEVICE=txtwrite", "-o", "-", manual)
    text = " ".join(result.stdout.decode("utf-8").split())
    numbers = re.findall(r"([0-9]{2}) / 17", text)
    assert numbers == [f"{i:02}" for i in range(2, 18)], numbers
    for name in ("Tony", "Bruno", "Vega", "Manu", "Camu", "Gavi", "Pita", "Indalín"):
        assert name in text, name
    with (root / "juego/guia/pistas.csv").open(encoding="utf-8") as file:
        signs = [p for p in csv.DictReader(file) if p["tipo"] == "señal"]
    assert len(signs) == text.count("Señal verde a") == 8
    for sign in signs:
        assert sign["nombre"] in text, sign["nombre"]
        assert f"Señal verde a {sign['metro']} m" in text, sign
    print(f"{manual} · 17 páginas, 8 pilotos y 8 desvíos verificados.")


def check_video(name, minimum, count):
    probe = invoke("ffprobe", "-v", "error", "-show_streams", "-show_chapters", "-of", "json", name)
    data = json.loads(probe.stdout)
    streams = [s for s in data["streams"] if s["codec_type"] in ("audio", "video")]
    assert len(streams) == 2
    chapters = data["chapters"]
    assert len(chapters) == count and chapters[-1]["tags"]["title"] == "Clasificación"
    previous = 0
    for chapter in chapters:
        assert abs(float(chapter["start_time"]) - previous) < .02
        assert float(chapter["end_time"]) > previous and chapter["tags"]["title"]
        previous = float(chapter["end_time"])
    video, audio = sorted(streams, key=lambda s: s["codec_type"], reverse=True)
    assert video["codec_name"] == "h264" and video["avg_frame_rate"] == "30/1"
    assert (video["width"], video["height"]) == (1280, 720)
    assert audio["codec_name"] == "aac" and audio["sample_rate"] == "24000" and audio["channels"] == 1
    seconds, sound = float(video["duration"]), float(audio["duration"])
    assert abs(seconds - previous) < 1 / 30
    assert seconds >= minimum and abs(sound - seconds) < 1 / 30
    assert abs(int(video["nb_frames"]) - seconds * 30) < 1
    decode = invoke("ffmpeg", "-hide_banner", "-nostats", "-xerror", "-threads", "4", "-i", name,
                    "-af", "volumedetect", "-f", "null", "-")
    result = re.search(rb"mean_volume: (-?[0-9.]+) dB", decode.stderr)
    assert result and float(result[1]) > -52, "La pista de audio puede estar vacía"
    print(f"{name} · {seconds:.2f} s, {count} capítulos, {video['nb_frames']} fotogramas, "
          f"sonido a {float(result[1]):.1f} dB de media.")


if __name__ == "__main__":
    check_pdf()
    check_video("TonyKart.mp4", 60, 10)
    check_video("Carrera-Zapillo.mp4", 90, 5)
