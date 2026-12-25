# Motor de Tony Kart · Almería

La versión 1.4.2 es un APK universal con paquete `es.tonykart.almeria`, actividad `.Tony`, SDK mínimo 23 y objetivo 35. Requiere OpenGL ES 3.0. El juego ocupa siempre la pantalla completa y no admite pantalla dividida. La interfaz se controla con la pantalla táctil en horizontal, o con un teclado o un mando.

[Portada](../README.md) · [Guía del jugador](GUIA.md) · [Plan](../PLAN.md) · [Resultados de las pruebas](PRUEBAS.md) · [Referencias y recursos](REFERENCIAS.md)

## Compilar e instalar

Ejecuta los comandos en la raíz del repositorio, donde están `AGENTS.md` y la carpeta `juego/`. Si tienes la entrega completa, esa raíz es `proyecto/`. En el ZIP de fuentes es `tony-kart/`.

La compilación usa Bash en Linux x86-64, Python 3, JDK 21, Android SDK con la plataforma 35, Build Tools 35.0.0 y NDK para Linux. La entrega se compiló con el NDK 30.0.16248370. No requiere Gradle, Android Studio ni descargas durante la compilación.

```bash
export ANDROID_SDK_ROOT="$HOME/Android/Sdk"
export ANDROID_NDK_HOME="$ANDROID_SDK_ROOT/ndk/30.0.16248370"
export JAVA_HOME="/ruta/al/jdk-21"
juego/tools/compilar.sh
juego/tools/validar.sh
```

Sustituye las tres rutas por las instaladas en tu equipo. También puedes dejar que [env.sh](tools/env.sh) las detecte. Admite `ANDROID_HOME`, busca el NDK más reciente instalado bajo el SDK y permite indicar el directorio de las Build Tools en `BUILD_TOOLS`. En el equipo de desarrollo puede aprovechar el SDK y el JDK locales de `$HOME/.cache/mmusic-dev`.

El script compila C++17 con Clang para `arm64-v8a`, `armeabi-v7a`, `x86` y `x86_64`. Combina los recursos de AAPT2 y el DEX de D8 con las cuatro bibliotecas sin comprimir. Alinea el APK, lo firma con los esquemas v1, v2 y v3 y verifica la firma antes de escribir `TonyKart.apk`. El resumen queda en `build/android/sha256.txt`. El validador comprueba también el manifiesto, los símbolos JNI, los ocho pilotos, la ausencia de permisos y la alineación de las bibliotecas y los segmentos ELF a 16 KiB.

Para instalar desde el ordenador con un dispositivo de desarrollo autorizado, puedes usar las herramientas de plataforma del SDK.

```bash
"$ANDROID_SDK_ROOT/platform-tools/adb" install -r TonyKart.apk
"$ANDROID_SDK_ROOT/platform-tools/adb" shell am start -W -n es.tonykart.almeria/.Tony
```

Para [instalar directamente en el móvil](../README.md#instalar-en-android) solo necesitas `TonyKart.apk`. Si la app ya estaba instalada, comprueba la firma antes de actualizar. Desinstalarla borra el perfil.

### Firma de las actualizaciones

En la primera compilación sin clave, el script genera una identidad nueva en `.firma/` con acceso restringido. Conserva una copia privada de esa carpeta completa. La identidad es independiente de la de Isla Turbo. La clave y la contraseña quedan fuera de Git y del ZIP de fuentes.

Para actualizar esta entrega, reutiliza la firma original de Tony Kart. En otro árbol de trabajo puedes definir `TONY_FIRMA` con la ruta absoluta de la carpeta de firma existente. Incrementa `versionCode` y revisa `versionName` en [el manifiesto](android/AndroidManifest.xml). Una copia de fuentes compilada con una clave recién generada no puede actualizar la instalación anterior.

### Publicación automática

Al subir una etiqueta `vX.Y.Z`, el flujo `.forgejo/workflows/publicar.yml` ejecuta `juego/tools/publicar.sh` en la forja. El script lanza `comprobar.sh`, compila, valida, firma y crea la versión con `TonyKart.apk` y la lista de cambios, que sale de los mensajes de commit desde la etiqueta anterior.

```bash
git tag v1.0.1 && git push origin main v1.0.1
```

- La etiqueta debe coincidir con `android:versionName`. Si no coincide, no se publica.
- La clave de firma llega por los secretos `TONY_FIRMA_P12` (`tony.p12` en base64) y `TONY_FIRMA_CLAVE` del repositorio en la forja. El script compara la huella del APK con `juego/tools/firma.sha256` y se niega a publicar un APK firmado con otra clave.
- Con la variable `ESPEJO_GITHUB_REPO` (`usuario/repositorio`) y el secreto `ESPEJO_GITHUB_TOKEN`, la misma versión se repite en GitHub. GitHub no recibe la clave.
- `.forgejo/workflows/ensayo.yml` repite los mismos pasos con una clave desechable y sin publicar. Se lanza a mano o al cambiar los scripts de compilación. En un clon limpio equivale a `juego/tools/publicar.sh ensayo`.
- El trabajo usa la imagen `ci-android:local` del servidor (etiqueta `android` del runner). `TONY_SERIE=1` compila de uno en uno para máquinas con poca memoria.

## Cómo funciona

| Archivos de `motor/` | Responsabilidad |
| --- | --- |
| [catalogo.h](motor/catalogo.h), [pista.cpp](motor/pista.cpp) | Pilotos, prestaciones, colores, zonas y puntos de control de los ocho recorridos. La subdivisión de Chaikin suaviza cada polígono y se toma una muestra por metro. El mapa y el recorrido 3D comparten esas muestras. |
| [carrera.cpp](motor/carrera.cpp) | Paso fijo de 1/120 s. Avance por la pista, desplazamiento lateral, giro, altura, adherencia, rebufo, frenado, ataques, colisiones y rivales. En el cruce de meta del jugador se clasifican los rivales que quedan por la distancia recorrida. |
| [juego.cpp](motor/juego.cpp), [progreso.cpp](motor/progreso.cpp) | Pantallas, toques, reglas del campeonato, premios y tiempos. Cada copa guarda su propio piloto, coche, pintura, dificultad y puntos después de cada prueba. El dibujo mezcla los dos últimos pasos de la simulación para que el avance sea uniforme a cualquier frecuencia de pantalla. |
| [escenario.cpp](motor/escenario.cpp), [ciudad.cpp](motor/ciudad.cpp), [mar.cpp](motor/mar.cpp), [litoral.cpp](motor/litoral.cpp), [centro.cpp](motor/centro.cpp), [paisaje.cpp](motor/paisaje.cpp) | Calzada, ambiente y arquitectura de los barrios. Se construyen por secciones y se descartan las que están fuera de la vista. |
| [pilotos.cpp](motor/pilotos.cpp), [coches.cpp](motor/coches.cpp), [escena.cpp](motor/escena.cpp) | Mallas, poses, ruedas, sombras de contacto, panorámica de salida, seguimiento, cámara del garaje y celebraciones. |
| [vista.cpp](motor/vista.cpp), [malla.h](motor/malla.h), [pincel.inc](motor/pincel.inc) | OpenGL ES, iluminación, materiales, geometría, rótulos, retratos e interfaz en pantalla. El mundo se dibuja con descarte de caras traseras: `box`, `rod` con tapas, `ball` y `roundBox` son volúmenes cerrados y orientan sus caras hacia fuera; `tri`, `quad`, `ground` y `face` son piezas planas y se emiten por las dos caras. Una pieza cerrada que se vea desde dentro o desde abajo necesita fondo. Hay dos variantes del sombreador del mundo: la que no descarta píxeles dibuja lo opaco, y la de recorte dibuja los rótulos del escenario, que `Mesh::apart` coloca al final de cada sección, y las secciones que pueden quedar entre la cámara y el piloto. |
| [interfaz.cpp](motor/interfaz.cpp), [menus.cpp](motor/menus.cpp), [marcador.cpp](motor/marcador.cpp), [meta.cpp](motor/meta.cpp) | Una misma definición de controles genera las zonas táctiles y su dibujo. La escala respeta los márgenes de los recortes de pantalla. |
| [audio.cpp](motor/audio.cpp), [android.cpp](motor/android.cpp) | Mezcla de música y efectos a 24 kHz en mono y comunicación por JNI con Android. |

La [actividad Java](android/es/tonykart/almeria/Tony.java) gestiona el ciclo de vida, la superficie de OpenGL, los toques simultáneos, el modo inmersivo y un hilo de audio con `AudioTrack`. Dibuja un fotograma cada uno o varios refrescos de la pantalla para quedar entre 60 y 120 imágenes por segundo, también a 90, 120 o 144 Hz. Cuando se salta refrescos, desde Android 11 indica al sistema ese ritmo con `Surface.setFrameRate`, para que pueda bajar el refresco de la pantalla sin parpadeo. Envía al motor la marca de tiempo de cada refresco para que el avance del juego siga a la pantalla. Mantiene la pantalla encendida solo en la panorámica de salida y en carrera. Con el acelerador manual, el motor pausa la carrera tras 75 segundos sin entradas, y la pantalla vuelve a regirse por el tiempo de espera del sistema. Una pérdida de foco pausa la carrera y suelta los controles. Si se destruye el proceso, se recupera el progreso guardado entre carreras. Si durante la carrera el dispositivo no sostiene ese ritmo, el motor lo detecta con las marcas de vsync ([cadencia.h](motor/cadencia.h)) y la actividad salta un refresco más, sin bajar de 30 imágenes por segundo.

Los datos se escriben en las preferencias privadas de la aplicación, en dos ficheros. Si el perfil no se puede leer, la actividad guarda una copia en la clave `progreso-ilegible` antes de sobrescribirlo. `tony` guarda el perfil, que cambia con cada ajuste. `tony-fantasmas` guarda las trazadas de los fantasmas, que solo se reescriben al batir un récord y se encolan antes que el perfil. Cada trazada lleva su tiempo y solo se adjunta al récord con el que se grabó. Un perfil de una versión anterior, con las trazadas dentro, se lee igual y se reparte en el primer guardado. Si falta el fichero de trazadas o está dañado, se conservan las marcas y se corre sin fantasma. El formato binario contiene una cabecera de versión, campos de tamaño explícito en orden little endian y un CRC. Un perfil dañado se descarta sin interpretar índices fuera de rango. Cada contrarreloj guarda hasta 30 minutos de la mejor carrera por circuito, con posición, ángulo y altura cada 100 ms. La reproducción interpola las muestras y el fantasma no tiene colisiones.

## Pruebas en Linux

Además del JDK y el NDK, instala G++ con C++17, EGL, Mesa con soporte para OpenGL ES y llvmpipe, libpng y zlib con sus cabeceras de desarrollo. En Debian los paquetes habituales son `g++`, `libegl1`, `libegl-mesa0`, `libgles2`, `libgl1-mesa-dri`, `libpng-dev` y `zlib1g-dev`.

```bash
juego/tools/comprobar.sh
juego/tools/sanitizar.sh
```

El primer script ejecuta las reglas, la comparación de tiempos, el recuento de reservas de C++, las entradas, la revisión de escenarios y las capturas de tres formatos. El segundo compila las pruebas del motor con AddressSanitizer y UndefinedBehaviorSanitizer. Si LeakSanitizer comunica que el entorno bloquea su inspección de hilos, el script avisa y repite sin comprobar fugas. Para ese caso también se puede ejecutar `ASAN_OPTIONS=detect_leaks=0 juego/tools/sanitizar.sh`.

Para aislar un problema se puede compilar y ejecutar una sola prueba.

```bash
juego/tools/host.sh prueba && build/host/prueba
juego/tools/host.sh ritmo && build/host/ritmo
juego/tools/host.sh memoria && build/host/memoria
juego/tools/host.sh entrada && build/host/entrada
juego/tools/host.sh despeje && build/host/despeje
juego/tools/host.sh capturas && build/host/capturas
build/host/capturas ancha
build/host/capturas tableta
```

Las pruebas gráficas crean superficies EGL sin ventana. Los PNG se escriben en `build/capturas/`, `build/ancha/` y `build/tableta/`. La prueba `entrada` llama a la implementación JNI con matrices de prueba y tres contextos EGL. El ensayo con la actividad Android está documentado aparte en [PRUEBAS.md](PRUEBAS.md).

## Carrera de prueba en Android

En un emulador o teléfono de desarrollo con el APK del juego ya instalado, se puede ensayar el motor de ese mismo APK mediante [instrumentación de Android](tests/android/Carrera.java). Se ejecuta en el proceso del juego y Android cierra la actividad al iniciar el ensayo. Termina primero cualquier carrera que quieras conservar.

```bash
juego/tools/prueba-android.sh
adb="$ANDROID_SDK_ROOT/platform-tools/adb"
"$adb" install -r -t build/prueba-android/Prueba.apk
"$adb" shell am instrument -w es.tonykart.pruebas/.Carrera
```

El paquete de prueba solo se instala con `-t` y requiere la misma identidad de firma que el juego. No contiene una segunda copia del motor. El ensayo crea su propia superficie EGL de 640 × 320, comprueba los datos guardados si los hay y comienza una carrera con un perfil temporal en memoria. Utiliza las funciones JNI de inicio, tamaño, toques, dibujo, audio, pausa y vuelta atrás. La comprobación de la llegada lee el puesto del perfil binario devuelto al terminar. Busca `TK_ANDROID_OK` en la salida. Esta prueba prescinde de la ventana de la actividad, la pantalla táctil física y los altavoces.

Para obtener las imágenes de carrera y meta antes de desinstalar el paquete de prueba, ejecuta la variante con capturas. Con `-e modo pistas` se recorren las ocho selecciones de circuito, panorámicas y parrillas de salida en una prueba más corta.

```bash
"$adb" shell am instrument -w -e capturas si es.tonykart.pruebas/.Carrera >build/instrumentacion.log
python3 juego/tools/extraer-capturas.py build/instrumentacion.log
"$adb" shell am instrument -w -e capturas si -e modo pistas es.tonykart.pruebas/.Carrera >build/rutas.log
python3 juego/tools/extraer-capturas.py build/rutas.log
```

Al terminar las pruebas usa `"$adb" uninstall es.tonykart.pruebas` para retirar solo el paquete de instrumentación.

El programa valida el CRC32 de cada JPEG y lo escribe en `build/prueba-android/`. En una consola serie de emulador donde `am instrument` no encuentre el entorno de ejecución de Java, la actividad de prueba `es.tonykart.pruebas/.Inicio` inicia la misma instrumentación mediante `Context.startInstrumentation`. Solo se puede lanzar desde un proceso autorizado con el permiso de sistema `DUMP`, como la consola de desarrollo. Requiere el paquete de prueba instalado. Las imágenes y el resultado salen por `logcat -v raw -s TonyPrueba:I`. Esta actividad auxiliar existe únicamente en el APK de pruebas.

En esa consola, con ambos APK ya instalados, se puede iniciar el registro y a continuación la actividad auxiliar.

```bash
logcat -T 1 -v raw -s TonyPrueba:I </dev/null &
cmd activity start -n es.tonykart.pruebas/.Inicio </dev/null 2>&1 | cat
```

Cuando aparezca `TK_ANDROID_OK`, puedes repetir el segundo comando con `--es modo pistas` antes de las redirecciones para probar los ocho trazados.

## Guía, vídeo, rótulos e icono

```bash
juego/tools/guia.sh
juego/tools/guia.sh --capturas
juego/tools/video.sh
juego/tools/video.sh carrera
python3 juego/tools/medios.py
```

- El primer comando genera `Guia-Tony-Kart.pdf` con los recursos de [guia/](guia/). Usa Inter e Inter Display, Python 3 con Cairo, PyGObject, Pango, PangoCairo y GdkPixbuf. Se puede seleccionar el intérprete con `PYTHON_CAIRO`. El predeterminado es `/usr/bin/python3`.
- El segundo vuelve a producir las capturas, retratos y datos de pista desde el motor, actualiza los archivos versionados y rehace el PDF. Revisa los consejos de cada recorrido al cambiar el trazado.
- Los dos comandos de vídeo generan `TonyKart.mp4` y `Carrera-Zapillo.mp4`. Requieren FFmpeg con libx264 y AAC, además de ffprobe. [demo.cpp](tests/demo.cpp) acciona los mandos del juego, dibuja cada fotograma en Linux y graba el audio del mezclador. El resumen combina escenas. La carrera de El Zapillo transcurre seguida desde la presentación hasta los resultados. El vídeo se codifica a 1280 × 720 y 30 imágenes por segundo. Su cadencia no mide el rendimiento del móvil.
- Los capítulos se calculan al mostrar cada panorámica y al cruzar la meta en cada vuelta. El último comando necesita también Ghostscript. Comprueba las 17 páginas del PDF, los datos de los ocho desvíos, los capítulos y la decodificación completa, la duración y el nivel de sonido de los vídeos.
- Para cambiar los rótulos, `python3 juego/tools/letras.py` usa Pillow, Fontconfig e Inter Display Black. Los glifos comprimidos ya están en [datos/](datos/). Para regenerar los iconos ejecuta `juego/tools/host.sh icono && build/host/icono && build/host/icono adaptativo`. El formateo del C++ se hace con `juego/tools/formato.sh`.

### Portada y mapas de GitHub

Las imágenes de la [portada](../README.md) y los [mapas de la guía](GUIA.md#mapas-y-atajos) están en Git. El APK, el manual en PDF y los dos vídeos se distribuyen por separado.

- Si cambian las pistas, actualiza las capturas con `juego/tools/guia.sh --capturas` y ejecuta `python3 juego/tools/mapas.py`. El script dibuja los ocho SVG desde [pistas.csv](guia/pistas.csv). Revisa las indicaciones del desvío en cada ficha.
- Para rehacer la [animación de diez segundos](guia/avance.webp), genera `TonyKart.mp4` con `juego/tools/video.sh` y ejecuta `juego/tools/avance.sh`. Utiliza FFmpeg con `libwebp_anim`. Si cambia el montaje de la presentación, ajusta los intervalos de fotogramas en [avance.sh](tools/avance.sh). La alternativa estática es [portada.jpg](guia/portada.jpg).
