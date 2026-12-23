#!/usr/bin/env bash
# Paquete de instrumentación separado. No instala nada ni contiene el motor.
set -euo pipefail
source "$(dirname "$0")/env.sh"
JAR="$SDK/platforms/android-35/android.jar"
A=build/prueba-android
dir="${TONY_FIRMA:-.firma}"
if [[ ! -f "$dir/tony.p12" || ! -f "$dir/clave" || ! -f TonyKart.apk ]]; then
    echo "Compila primero TonyKart.apk con la misma identidad que usará la prueba." >&2
    exit 1
fi
mkdir -p "$A/dex" "$A/classes"
"$BT/aapt2" link -I "$JAR" --manifest juego/tests/android/AndroidManifest.xml -o "$A/base.apk"
javac --release 8 -Xlint:-options -encoding UTF-8 -cp "$JAR" -d "$A/classes" juego/tests/android/*.java
"$BT/d8" --min-api 23 --release --lib "$JAR" --output "$A/dex" "$A/classes"/es/tonykart/pruebas/*.class
python3 - "$A" <<'PY'
from pathlib import Path
import sys
import zipfile
base=Path(sys.argv[1])
with zipfile.ZipFile(base/'base.apk','a') as apk:
    apk.write(base/'dex/classes.dex','classes.dex',zipfile.ZIP_DEFLATED)
PY
"$BT/zipalign" -f 4 "$A/base.apk" "$A/alineado.apk"
"$BT/apksigner" sign --ks "$dir/tony.p12" --ks-key-alias tony --ks-pass file:"$dir/clave" \
    --v4-signing-enabled false --out "$A/Prueba.apk" "$A/alineado.apk"
certificate() {
    "$BT/apksigner" verify --print-certs "$1" | grep 'certificate SHA-256 digest:'
}
original="$(certificate TonyKart.apk)"
testcert="$(certificate "$A/Prueba.apk")"
[[ -n "$original" && "$original" == "$testcert" ]]
echo "Las firmas del juego y del paquete de instrumentación coinciden."
sha256sum "$A/Prueba.apk"
