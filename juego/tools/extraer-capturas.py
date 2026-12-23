#!/usr/bin/env python3
"""Extrae sin modificar los JPEG de la salida de Carrera con capturas activadas."""
import base64
from pathlib import Path
import re
import sys
import zlib

folder = Path(__file__).resolve().parents[2] / "build" / "prueba-android"
folder.mkdir(parents=True, exist_ok=True)
log = (Path(sys.argv[1]).read_bytes() if len(sys.argv) > 1 else sys.stdin.buffer.read()).replace(b"\r", b"")
# La consola serie puede intercalar un mensaje del kernel a mitad de una línea de Logcat.
log = re.sub(rb"\[\s*\d+\.\d+\] [^\n]*\n", b"", log)
found = set()
for match in re.finditer(rb"^TK_IMAGEN (carrera|meta|pista[1-8]) (\d+)\n(.*?)^TK_FIN_IMAGEN \1", log, re.M | re.S):
    name, checksum, data = match.groups()
    raw = base64.b64decode(b"".join(re.findall(rb"^TKJ([A-Za-z0-9+/=]+)", data, re.M)), validate=True)
    if zlib.crc32(raw) != int(checksum) or not raw.startswith(b"\xff\xd8") or not raw.endswith(b"\xff\xd9"):
        raise ValueError(f"Captura incompleta en {name.decode()}")
    path = folder / ("android-" + name.decode() + ".jpg")
    path.write_bytes(raw)
    print(f"{path.name} · {len(raw)} bytes y CRC correcto.")
    found.add(name)
if not found:
    raise SystemExit("Faltan capturas completas. Activa la opción -e capturas si.")
