# Comprobación de Tony Kart · Almería 1.2.0

La versión 1.1.0 mejoró la fluidez, los mandos táctiles, la interfaz y el equilibrio de los coches. La 1.2.0 añade el control con teclado y mando, limita la carga del derrape a las curvas, endurece Paseo para quien no gira, pide confirmación al reiniciar, lleva de la meta a los circuitos y hace sonar el aviso de tomate. Sus cambios se comprobaron en el motor en Linux y en el paquete. Las pruebas en el emulador de Android 15 y la comparación byte por byte de esta página se hicieron con la versión 1.0.0 y no se han repetido. Ninguna versión se ha medido en un teléfono físico.

El APK de la entrega se compiló y se firmó localmente. Las instrucciones para reproducir los ensayos están en el [manual técnico](README.md). Se completó una carrera de tres vueltas con el motor del APK en Android y se ejecutaron las series comparativas en Linux.

## APK y código fuente

| Propiedad | Resultado |
| --- | --- |
| Aplicación | `es.tonykart.almeria`, versión 1.2.0, código 3 |
| Tamaño del APK | 2.577.283 bytes |
| SHA-256 del APK | Cambia en cada compilación por las marcas de tiempo. El de cada versión publicada figura en su lista de cambios. El de la 1.0.0 entregada fue `251a79ce43043cb5d51034a058f35f8deb18a25956f802ce54c441f942f6e94e`. |
| SHA-256 del certificado de firma | `492940cdd1f6ffe542e751261c6c9c8ef6d86149ec8283c0c29b2c7766d52ee0` |
| Requisitos declarados | Android 6.0 o posterior, SDK mínimo 23, objetivo 35, OpenGL ES 3.0 |
| Paquete | Firma v1, v2 y v3 verificada. Sin permisos declarados. Sin credenciales incluidas. |
| Bibliotecas | ARM de 32 y 64 bits, x86 y x86-64. Las cuatro pasaron la comprobación de símbolos JNI, segmentos ELF y alineación de 16 KiB. |

Se extrajo el código de la revisión `81bff1c` con `git archive` y se compiló sin reutilizar los objetos de trabajo. Se utilizó el mismo certificado. Todos los archivos internos, incluidos el manifiesto, el DEX, los iconos y las cuatro bibliotecas, coincidieron byte por byte con los del APK entregado. Las marcas de tiempo del contenedor ZIP y la firma de ese contenedor pueden cambiar en otra compilación. Para comprobar el archivo que recibiste, usa la suma de esta tabla.

## Android 15

Se usó un emulador temporal x86-64 con la imagen Google APIs de nivel 35, pantalla horizontal de 960 × 480 y OpenGL ES 3.0 mediante SwiftShader. Se instaló una primera compilación y luego se actualizó con el APK entregado mediante `cmd package install -r`. La actualización devolvió `Success`. El arranque en frío de `es.tonykart.almeria/.Tony` devolvió `Status: ok` y el registro nativo confirmó el inicio del motor.

La [portada](guia/android-portada.png) y el [garaje con el Fórmula seleccionado](guia/android-garaje.png) son capturas directas de la aplicación Android. Los toques de prueba se enviaron con el comando `input` de la consola del emulador. Tras cerrar el proceso, la prueba de instrumentación volvió a leer el perfil privado. Verificó su CRC y recuperó a Tony con el Fórmula, la combinación seleccionada en la captura.

En una segunda prueba se ejecutó el motor instalado mediante [instrumentación](tests/android/Carrera.java) sobre una superficie EGL independiente de 640 × 320. Se eligió a Indalín con el Fórmula, se omitió el tutorial, se pausó y se reanudó la carrera. Con giro asistido, gas automático y pulsaciones de objeto, Indalín completó las tres vueltas de El Zapillo en Paseo. Ganó con un tiempo de juego de **1:55,20** y obtuvo la pintura Noche. Se comprobó el puesto en el perfil temporal, la presencia de sonido en el búfer PCM y la ausencia de errores devueltos por OpenGL en los fotogramas de prueba. La instrumentación devolvió `TK_ANDROID_OK`.

| Durante la carrera | Tras cruzar la meta |
| --- | --- |
| ![Indalín al volante del Fórmula](guia/android-carrera.jpg) | ![Clasificación y premio de la victoria](guia/android-meta.jpg) |

Una ejecución con `modo pistas` cambió de piloto y de coche, seleccionó cada recorrido, dibujó la panorámica y la parrilla de salida, pausó la carrera y volvió a la portada. Las ocho transiciones se completaron. Se verificaron los CRC32 de las diez imágenes de instrumentación. Estas ocho panorámicas proceden del emulador.

| Copa del Mar | Copa de la Alcazaba |
| --- | --- |
| ![El Zapillo](guia/android-pista1.jpg) | ![Puerta Purchena](guia/android-pista5.jpg) |
| ![Cable Inglés](guia/android-pista2.jpg) | ![La Catedral](guia/android-pista6.jpg) |
| ![Puerto](guia/android-pista3.jpg) | ![La Chanca](guia/android-pista7.jpg) |
| ![Feria del Andarax](guia/android-pista4.jpg) | ![La Alcazaba](guia/android-pista8.jpg) |

El entorno carecía de aceleración KVM. Durante la emulación por software hubo avisos de falta de respuesta de la interfaz y del proceso del sistema Android, incluso durante el arranque. La interfaz llegó a quedarse en la pantalla de bloqueo. El emulador también registró un error de búfer de imagen durante la sesión. La prueba de carrera se ejecutó aparte de la ventana táctil con entradas programadas y sin salida física de audio. Quedan sin medir en un teléfono real la fluidez, la latencia táctil y sonora, el consumo y la temperatura. La versión mínima de Android y las otras arquitecturas se comprobaron en el paquete.

## Carreras, mandos y guardado

- [prueba.cpp](tests/prueba.cpp) completó **144 carreras de tres vueltas** con siete rivales, cubriendo cada combinación de pista, vehículo y dificultad. La entrada de referencia mantuvo el gas, la ayuda alta y el uso de objetos en cuanto estuvieran disponibles. Con el volante centrado, los tiempos estuvieron entre 114,7 y 147,4 segundos. Se registraron 523 saltos y 963 recogidas de objetos. El puesto medio fue 3,46 en Paseo, 3,71 en Sport y 7,27 en Experto. En la versión 1.1.0 ese conductor que no gira quedaba 1,12 de media en Paseo.
- La misma prueba comprueba el equilibrio de los seis coches: sin tocar la pantalla quedan a menos de 7,5 segundos de media en los ocho circuitos, el Fórmula corre más en recta, el Buggy alarga más el mismo turbo y el Todoterreno pasa por curva más deprisa que el Retro. Con un conductor programado que busca rampas, turbos y atajos, la diferencia entre el coche más rápido y el más lento fue de 1,4 segundos en contrarreloj (antes 14,6).
- Se comprobaron los seis poderes, el reparto por posición, la protección tras un impacto, el escudo, la recolocación y el acceso al atajo de las ocho pistas. También se recorrieron las ocho sin ayuda de giro, con pulsaciones de 125 ms y sin chocar con las barreras en esa prueba. Cambiar solo la pintura conservó el tiempo de llegada.
- Un tomate dirigido a un rival atraviesa a los pilotos que ya han cruzado la meta. El avance dibujado se mantuvo uniforme, con menos de un 5 % de variación, a 60, 90 y 144 Hz con fluctuación de reloj. La espera en la pausa no acorta la cuenta de reanudación. Los mandos de conducción responden hasta el borde físico de la pantalla y en la franja entre las flechas, con y sin recortes. Con marcas de vsync el tiempo de juego sigue a la pantalla aunque el hilo de dibujo se retrase. Los toques de derrape y freno al cruzar la meta no pulsan los botones de resultados, que se activan pasados 0,75 s. Dos toques seguidos sobre «Salir» en la pausa vuelven a la pausa. Un tomate dirigido a otro piloto avisa si viene por el carril del jugador. El altavoz de la portada deja en silencio la salida del mezclador. Estas comprobaciones se hicieron en el motor en Linux.
- Se probaron las 48 combinaciones de piloto y coche, el giro del modelo en el garaje, el cambio de gas, el tutorial, varios dedos simultáneos, el derrape, la pausa y la vuelta a la portada. Las áreas táctiles se comprobaron en siete configuraciones de resolución y márgenes.
- Se alternaron dos campeonatos completos. Se reconstruyó el perfil tras cada prueba y se verificaron los puntos, el desempate, la reanudación, los trofeos y las pinturas.
- Se establecieron ocho récords y se compitió contra ellos en ocho intentos más lentos. Se comprobó que la trayectoria guardada mantuviera su precisión y que un intento peor conservara la marca. Se rechazaron perfiles con corrupción, truncamiento, índices inválidos o exceso de tamaño.
- Se comprobaron los temas de las ocho zonas, los efectos y la salida de silencio del mezclador.
- El derrape solo carga turbo girando hacia una curva, la que se pisa o la que empieza 20 metros por delante: en la recta de salida y a contramano la carga se queda en cero, y hacia la curva alcanza «¡Suelta!». Antes, alternar el derrape a ciegas bajaba el tiempo de 118,7 a 100,7 segundos. Ahora ese mismo gesto tarda 128,3 segundos, 9 más que conducir trazando. Encadenar derrapes hacia cada curva sigue siendo la forma más rápida de correr (111,0 segundos con entradas automatizadas).
- «Reiniciar» pide confirmación cuando la carrera ya ha empezado y dos toques seguidos no la confirman. «Circuitos» lleva de la meta a la selección de recorrido. El aviso de tomate suena una sola vez al aparecer.
- Con teclado o mando se alcanza con las flechas cada botón de la portada, los menús, la pausa, la confirmación y la meta en tres formatos de pantalla. También se comprobaron el giro, el derrape, el freno, el objeto y la pausa por teclas, y que una tecla mantenida se suelta al pausar. La traducción de teclas y ejes de Android y la salida de sonido de baja latencia solo se han compilado: no se han probado en un dispositivo.

### Qué aporta conducir

[ritmo.cpp](tests/ritmo.cpp) ejecutó además **192 parejas de carreras**. Cada pareja empieza con los mismos valores de pista, coche, piloto, dificultad y semilla. Ambas usan la misma política de objetos. En una se deja el volante centrado con ayuda alta. En la otra, un programa toca las flechas y el derrape para buscar rampas, turbos y atajos. Los tiempos se comparan dentro de cada pareja. Son resultados de entradas automatizadas.

| Modo o dificultad | Tiempos que mejoraron | Ahorro medio en tres vueltas | Atajos tomados | Victorias con giro y derrape |
| --- | ---: | ---: | ---: | ---: |
| Paseo | 48 de 48 | 15,47 s | 138 de 144 | 48 |
| Sport | 48 de 48 | 14,71 s | 135 de 144 | 48 |
| Experto | 48 de 48 | 9,10 s | 135 de 144 | 18 |
| Contrarreloj | 48 de 48 | 17,79 s | 144 de 144 | Sin rivales |

## Gráficos, integración y memoria

- [entrada.cpp](tests/entrada.cpp) ejercitó la implementación JNI con matrices de prueba y tres contextos EGL de Mesa en Linux. Se probaron la entrada normalizada, el sonido, la pausa, el cambio de contexto, la cancelación de toques y la recuperación del perfil tras recrear el motor.
- [despeje.cpp](tests/despeje.cpp) muestreó los vértices e interiores de triángulos del escenario a la altura de los karts. No encontró zonas de decorado que obstruyeran la vía en ninguna pista. Es un muestreo geométrico.
- [capturas.cpp](tests/capturas.cpp) produjo 114 imágenes a 1280 × 720, 37 a 1560 × 720 con márgenes y otras 37 a 1024 × 768. Se usó Mesa 25.0.7 con llvmpipe y OpenGL ES 3.2. Se inspeccionaron los menús, las carreras, las panorámicas y los resultados.
- Se ejecutó la batería principal con AddressSanitizer y UndefinedBehaviorSanitizer sin errores detectados. La restricción del entorno sobre la inspección de hilos impidió completar LeakSanitizer. La repetición con `detect_leaks=0` terminó correctamente.
- [memoria.cpp](tests/memoria.cpp) comprobó índices y coordenadas de mallas durante 40 cargas de circuito. Tras cada grupo de ocho pistas, los contadores de las reservas ordinarias de C++ volvieron al valor inicial. La malla estática más grande ocupó 9,8 MiB en vértices e índices y el máximo de reservas contado en esta prueba fue de 18,5 MiB. El recuento excluye Java, el controlador gráfico y otras reservas externas a esos operadores de C++. También se guardaron y cargaron ocho fantasmas de 30 minutos, con un perfil binario de 1.152.299 bytes.

## Documentos y vídeos

Se renderizó `Guia-Tony-Kart.pdf` y se extrajo su texto con Ghostscript. Contiene 17 páginas, 38 imágenes, 78 enlaces internos y un índice de marcadores. Las indicaciones de los ocho desvíos se contrastaron con el fichero de trazados. También se pueden consultar en la [guía con mapas](GUIA.md#mapas-y-atajos).

Los vídeos se generaron con el motor C++, OpenGL ES y el mezclador de Tony Kart en Linux. La captura usa toques programados. Se decodificaron las dos pistas de imagen y sonido de principio a fin con FFmpeg. La diferencia de duración entre imagen y audio fue inferior a un fotograma.

| Grabación | Duración | Fotogramas a 30 por segundo | Capítulos |
| --- | ---: | ---: | ---: |
| `TonyKart.mp4` · [Avance](guia/avance.webp) | 87,27 s | 2.618 | 10 |
| `Carrera-Zapillo.mp4` | 121,37 s | 3.641 | 5 |

En la carrera completa, Pita cruza la meta en el Buggy en primera posición con un tiempo de 1:49,94. La grabación incluye la panorámica, la cuenta atrás y los resultados.
