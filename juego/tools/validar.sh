#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "$0")/env.sh"
AP="${1:-TonyKart.apk}"
"$BT/apksigner" verify --verbose --print-certs "$AP"
"$BT/zipalign" -P 16 -c 4 "$AP"
python3 - "$AP" "$TOOLCHAIN/bin/llvm-readelf" "$BT/aapt" <<'PY'
import struct,sys,zipfile,subprocess,tempfile,xml.etree.ElementTree as ET
from pathlib import Path
manifest = subprocess.check_output([sys.argv[3],'dump','badging',sys.argv[1]],text=True)
permissions = subprocess.check_output([sys.argv[3],'dump','permissions',sys.argv[1]],text=True)
print(manifest,permissions,sep='')
assert "package: name='es.tonykart.almeria'" in manifest
source = ET.parse('juego/android/AndroidManifest.xml').getroot()
for key in ('versionCode','versionName'):
    value = source.get('{http://schemas.android.com/apk/res/android}' + key)
    assert f"{key}='{value}'" in manifest
assert "launchable-activity: name='es.tonykart.almeria.Tony'" in manifest
tree = subprocess.check_output([sys.argv[3],'dump','xmltree',sys.argv[1],'AndroidManifest.xml'],text=True)
assert 'android.supports_size_changes' in tree
assert "sdkVersion:'23'" in manifest and "targetSdkVersion:'35'" in manifest
assert "uses-gl-es: '0x30000'" in manifest
assert "uses-permission" not in permissions
abis = ['arm64-v8a','armeabi-v7a','x86','x86_64']
with zipfile.ZipFile(sys.argv[1]) as apk:
    assert apk.testzip() is None
    assert len(set(apk.namelist()))==len(apk.namelist())
    assert {'AndroidManifest.xml','resources.arsc','classes.dex'} <= set(apk.namelist())
    assert not any(n.endswith(('.p12','.jks','.b64','.keystore')) for n in apk.namelist())
    for abi in abis:
        lib=apk.getinfo('lib/'+abi+'/libtony.so')
        assert lib.compress_type==zipfile.ZIP_STORED
        apk.fp.seek(lib.header_offset+26)
        offset=lib.header_offset+30+sum(struct.unpack('<HH',apk.fp.read(4)))
        assert offset%16384==0
        with tempfile.TemporaryDirectory() as tmp:
            path=Path(tmp)/'libtony.so'
            code=apk.read(lib)
            for name in ('Tony','Bruno','Vega','Manu','Camu','Gavi','Pita','Indalín'):
                assert name.encode() in code, (abi,name)
            path.write_bytes(code)
            elf=subprocess.check_output([sys.argv[2],'-l','-d','--dyn-syms',str(path)],text=True)
            assert all(int(line.split()[-1],16)>=16384 for line in elf.splitlines() if line.strip().startswith('LOAD'))
            assert 'TEXTREL' not in elf
            assert 'libc++_shared.so' not in elf
            for name in ['init','size','render','needsFrame','clock','lag','awake','touch','key','back','paused','unreadable','ghosts','pcm','quiet','muted']:
                assert 'Java_es_tonykart_almeria_Tony_'+name in elf
        print(abi,'OK')
PY
sha256sum "$AP"
