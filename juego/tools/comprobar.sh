#!/usr/bin/env bash
# Pruebas del motor y la interfaz sin instalar nada en un dispositivo.
set -euo pipefail
cd -P "$(dirname "$0")/../.."
export LP_NUM_THREADS="${LP_NUM_THREADS:-6}"
for test in prueba ritmo memoria entrada despeje capturas; do
    juego/tools/host.sh "$test"
    build/host/"$test"
done
build/host/capturas ancha
build/host/capturas tableta
for folder in capturas ancha tableta; do
    for name in portada garaje seleccion salida carrera derrape pausa resultado continuar fantasma trofeos; do
        test -s "build/$folder/$name.png"
    done
    printf '%s imágenes en build/%s\n' "$(find "build/$folder" -name '*.png' | wc -l)" "$folder"
done
echo "Motor, entradas, escenarios y capturas comprobados."
