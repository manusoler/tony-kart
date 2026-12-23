#!/usr/bin/env bash
# El montaje y la carrera continua comparten el ejecutable y el control táctil del juego.
set -euo pipefail
source "$(dirname "$0")/env.sh"
mode="${1:-resumen}"
case "$mode" in
    resumen) video="TonyKart.mp4" ;;
    carrera) video="Carrera-Zapillo.mp4" ;;
    *) echo "Usa resumen o carrera" >&2; exit 2 ;;
esac
juego/tools/host.sh demo
base="build/$mode"
LP_NUM_THREADS="${LP_NUM_THREADS:-7}" build/host/demo "$mode" "$base.pcm" "$base.ffmeta" 2>"$base.log" |
    ffmpeg -y -v error -f rawvideo -pix_fmt rgba -s 1280x720 -framerate 30 -i - \
        -vf "scale=out_color_matrix=bt709,format=yuv420p" -c:v libx264 -preset fast -crf 19 -threads 4 \
        -colorspace bt709 -color_primaries bt709 -color_trc bt709 -an "$base.mudo.mp4"
ffmpeg -y -v error -i "$base.mudo.mp4" -f s16le -ar 24000 -ac 1 -i "$base.pcm" \
    -f ffmetadata -i "$base.ffmeta" -map_metadata 2 -map_chapters 2 \
    -map 0:v:0 -map 1:a:0 -c:v copy -c:a aac -b:a 88k -movflags +faststart "$base.mp4"
ffmpeg -v error -xerror -i "$base.mp4" -f null -
mv -f "$base.mp4" "$video"
ffprobe -v error -show_entries stream=codec_type,codec_name,width,height,duration -of csv=p=0 "$video"
