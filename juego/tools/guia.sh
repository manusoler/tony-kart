#!/usr/bin/env bash
# La guía se puede regenerar a partir de las capturas incluidas en Git.
set -euo pipefail
cd -P "$(dirname "$0")/../.."
mkdir -p build juego/guia
if [[ "${1:-}" == "--capturas" ]]; then
    juego/tools/host.sh capturas
    build/host/capturas
    juego/tools/host.sh material
    build/host/material
    images=(grupo portada garaje ajustes seleccion modos derrape gas salida resultado continuar puntos4 fantasma record trofeos
            viaje{0,1,2,3,4,5,6,7}-1
            barrio0-0 barrio1-0 barrio2-1 barrio3-0 barrio4-3 barrio5-1 barrio6-0 barrio7-2)
    for name in "${images[@]}"; do
        ffmpeg -y -v error -i "build/capturas/$name.png" -frames:v 1 -pix_fmt yuvj444p -q:v 2 "juego/guia/$name.jpg"
    done
    cp build/capturas/{pistas.csv,objeto[1-6].png,cara[0-7].png} juego/guia/
fi
"${PYTHON_CAIRO:-/usr/bin/python3}" juego/tools/guia.py
