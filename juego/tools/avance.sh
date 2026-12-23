#!/usr/bin/env bash
# Cinco planos de dos segundos de la presentación grabada por tests/demo.cpp.
set -euo pipefail
cd -P "$(dirname "$0")/../.."
if [[ ! -s TonyKart.mp4 ]]; then
    echo "Genera la presentación con juego/tools/video.sh antes de crear el avance." >&2
    exit 1
fi
mkdir -p build
# Portada, Cable Inglés, Puerto, Feria y Alcazaba. La fuente va a 30 fotogramas por segundo.
seleccion="between(n,0,59)+between(n,986,1045)+between(n,1184,1243)+between(n,1362,1421)+between(n,2212,2271)"
ffmpeg -v error -threads 3 -i TonyKart.mp4 \
    -filter_complex "[0:v]select='$seleccion',setpts=N/30/TB,fps=12,scale=640:360:flags=lanczos:in_color_matrix=bt709:out_color_matrix=bt601,format=yuv420p[out]" \
    -map '[out]' -an -c:v libwebp_anim -compression_level 5 -quality 62 -loop 0 -y build/avance.webp
python3 - <<'PY'
from pathlib import Path
import struct
f = Path("build/avance.webp")
with f.open("rb") as stream:
    assert stream.read(4) == b"RIFF"
    stream.read(4)
    assert stream.read(4) == b"WEBP"
    tiempos = []
    while chunk := stream.read(4):
        tam, = struct.unpack("<I", stream.read(4))
        data = stream.read(tam)
        assert len(data) == tam
        if chunk == b"ANMF":
            tiempos.append(int.from_bytes(data[12:15], "little"))
        if tam % 2:
            stream.read(1)
assert len(tiempos) == 120 and abs(sum(tiempos) - 10000) < 10, "Revisa el montaje del vídeo"
f.replace("juego/guia/avance.webp")
PY
