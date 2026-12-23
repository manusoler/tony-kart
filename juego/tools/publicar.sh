#!/usr/bin/env bash
# Publica una versión desde CI: prueba, compila, valida y crea la versión con el APK
# y la lista de cambios en la forja (y, si está configurado, en su espejo de GitHub).
#
#   juego/tools/publicar.sh v1.0.1    publica la etiqueta v1.0.1
#   juego/tools/publicar.sh ensayo    hace todo con una clave desechable y no publica
#
# Variables al publicar:
#   TONY_FIRMA_P12, TONY_FIRMA_CLAVE  clave de firma (tony.p12 en base64 y su contraseña)
#   FORJA_API, FORJA_TOKEN            API de Forgejo (…/api/v1) y token con permiso de escritura
#   GITHUB_REPOSITORY                 «usuario/repositorio» en la forja
#   ESPEJO_GITHUB_REPO, ESPEJO_GITHUB_TOKEN   opcionales: repite la versión en GitHub
set -euo pipefail
source "$(dirname "$0")/env.sh"
etiqueta="${1:?Indica la etiqueta (vX.Y.Z) o «ensayo»}"
version="$(python3 - <<'PY'
import xml.etree.ElementTree as ET
print(ET.parse('juego/android/AndroidManifest.xml').getroot().get('{http://schemas.android.com/apk/res/android}versionName'))
PY
)"

tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
export TONY_FIRMA="$tmp/firma"
(umask 077; mkdir -p "$TONY_FIRMA")
if [[ "$etiqueta" == ensayo ]]; then
    # El ensayo deja en la raíz un APK firmado con otra clave: solo en CI o en un clon limpio.
    [[ ! -e .firma ]] || { echo "El ensayo no se hace en la carpeta de trabajo (existe .firma)." >&2; exit 1; }
    echo "Ensayo de la versión $version: clave desechable, no se publica nada."
else
    if [[ "$etiqueta" != "v$version" ]]; then
        echo "La etiqueta $etiqueta no coincide con la versión $version del manifiesto." >&2
        exit 1
    fi
    for nombre in TONY_FIRMA_P12 TONY_FIRMA_CLAVE FORJA_API FORJA_TOKEN GITHUB_REPOSITORY; do
        [[ -n "${!nombre:-}" ]] || { echo "Falta $nombre" >&2; exit 1; }
    done
    # Sin la clave de siempre no se publica: un APK con otra firma no actualiza las instalaciones.
    (umask 077
     printf '%s' "$TONY_FIRMA_P12" | base64 -d > "$TONY_FIRMA/tony.p12"
     printf '%s\n' "$TONY_FIRMA_CLAVE" > "$TONY_FIRMA/clave")
fi
unset TONY_FIRMA_P12 TONY_FIRMA_CLAVE

juego/tools/comprobar.sh
juego/tools/compilar.sh
juego/tools/validar.sh > "$tmp/validar.txt" || { cat "$tmp/validar.txt"; exit 1; }
tail -6 "$tmp/validar.txt"
rm -rf "$TONY_FIRMA"

huella="$(grep -i 'certificate SHA-256 digest' "$tmp/validar.txt" | head -1 | awk '{print $NF}')"
if [[ "$etiqueta" == ensayo ]]; then
    echo "Ensayo correcto. No se ha publicado nada."
    exit 0
fi
if [[ "$huella" != "$(tr -d '[:space:]' < juego/tools/firma.sha256)" ]]; then
    echo "El APK no está firmado con la clave de Tony Kart (huella $huella)." >&2
    exit 1
fi

# Lista de cambios: los commits desde la etiqueta anterior (o todos, en la primera versión).
anterior="$(git describe --tags --abbrev=0 --match 'v*' "$etiqueta^" 2>/dev/null || true)"
if [[ -n "$anterior" ]]; then rango="$anterior..$etiqueta"; else rango="$etiqueta"; fi
git log --reverse --format='%x1e%s%x1f%b' "$rango" > "$tmp/commits.txt"

ETIQUETA="$etiqueta" VERSION="$version" ANTERIOR="$anterior" TMP="$tmp" \
COMMIT="$(git rev-parse "$etiqueta^{commit}")" python3 - <<'PY'
import hashlib, json, os, sys, urllib.error, urllib.request, uuid
from pathlib import Path

etiqueta, version, tmp = os.environ['ETIQUETA'], os.environ['VERSION'], Path(os.environ['TMP'])
apk = Path('TonyKart.apk').read_bytes()

# --- Lista de cambios -------------------------------------------------------
cambios = []
for bloque in (tmp / 'commits.txt').read_text(encoding='utf-8').split('\x1e'):
    asunto = bloque.partition('\x1f')[0].strip()
    if asunto:
        cambios.append('- ' + asunto)
titulo = f'### Cambios desde {os.environ["ANTERIOR"]}\n\n' if os.environ['ANTERIOR'] else ''
partes = [titulo + ('\n'.join(cambios) or 'Sin cambios registrados.')]
partes.append(
    '### Instalación\n\n'
    'Descarga **TonyKart.apk** y ábrelo en el móvil (Android 6.0 o posterior). '
    'Si ya tienes una versión anterior, elige **Actualizar**: las partidas y los récords se conservan.\n\n'
    f'SHA-256: `{hashlib.sha256(apk).hexdigest()}`')
notas = '\n\n'.join(partes) + '\n'
print(notas)

# --- Publicación ------------------------------------------------------------
def pedir(metodo, url, cabeceras, datos=None, tipo='application/json'):
    cuerpo = json.dumps(datos).encode() if tipo == 'application/json' and datos is not None else datos
    peticion = urllib.request.Request(url, data=cuerpo, method=metodo, headers={
        'User-Agent': 'publicar-ci', 'Accept': 'application/json', **cabeceras,
        **({'Content-Type': tipo} if cuerpo is not None else {})})
    try:
        with urllib.request.urlopen(peticion, timeout=300) as respuesta:
            texto = respuesta.read()
            return respuesta.status, json.loads(texto) if texto else None
    except urllib.error.HTTPError as error:
        if error.code == 404 and metodo == 'GET':
            return 404, None
        sys.exit(f'{metodo} {url.split("?")[0]}: HTTP {error.code} {error.read()[:300]!r}')

def publicar(nombre, base, cabeceras, subir):
    """Crea la versión si no existe y le adjunta el APK si no lo tiene (se puede repetir)."""
    estado, version_publicada = pedir('GET', f'{base}/releases/tags/{etiqueta}', cabeceras)
    if estado == 404:
        _, version_publicada = pedir('POST', f'{base}/releases', cabeceras, {
            'tag_name': etiqueta, 'target_commitish': os.environ['COMMIT'],
            'name': f'Tony Kart {version}', 'body': notas})
    if any(a['name'] == 'TonyKart.apk' for a in version_publicada.get('assets') or []):
        print(f'{nombre}: la versión {etiqueta} ya tenía el APK.')
    else:
        subir(version_publicada)
        print(f'{nombre}: publicada la versión {etiqueta} con el APK.')

def subir_forja(v):
    limite = uuid.uuid4().hex
    cuerpo = (f'--{limite}\r\nContent-Disposition: form-data; name="attachment"; filename="TonyKart.apk"\r\n'
              'Content-Type: application/vnd.android.package-archive\r\n\r\n').encode() + apk + f'\r\n--{limite}--\r\n'.encode()
    pedir('POST', f'{forja}/releases/{v["id"]}/assets?name=TonyKart.apk', cabeceras_forja, cuerpo,
          f'multipart/form-data; boundary={limite}')

forja = f'{os.environ["FORJA_API"].rstrip("/")}/repos/{os.environ["GITHUB_REPOSITORY"]}'
cabeceras_forja = {'Authorization': 'token ' + os.environ['FORJA_TOKEN']}
publicar('Forja', forja, cabeceras_forja, subir_forja)

espejo, token = os.environ.get('ESPEJO_GITHUB_REPO', ''), os.environ.get('ESPEJO_GITHUB_TOKEN', '')
if espejo and token:
    cabeceras_gh = {'Authorization': 'Bearer ' + token, 'Accept': 'application/vnd.github+json',
                    'X-GitHub-Api-Version': '2022-11-28'}
    def subir_github(v):
        pedir('POST', f'https://uploads.github.com/repos/{espejo}/releases/{v["id"]}/assets?name=TonyKart.apk',
              cabeceras_gh, apk, 'application/vnd.android.package-archive')
    publicar('GitHub', f'https://api.github.com/repos/{espejo}', cabeceras_gh, subir_github)
else:
    print('GitHub: espejo sin configurar (ESPEJO_GITHUB_REPO y ESPEJO_GITHUB_TOKEN); se omite.')
PY
