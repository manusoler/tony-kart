# Tony Kart · Almería

Proyecto Android de karts 3D. Trabaja desde la carpeta que contiene este documento y la carpeta `juego/`. Consulta `PLAN.md` para el alcance aprobado, `README.md` para los jugadores y `juego/README.md` para el motor y las pruebas.

## Convenciones

- Escribe textos del juego, documentación, comentarios y mensajes de commit en español. Conserva los nombres Tony, Bruno, Vega, Manu, Camu, Gavi, Pita e Indalín.
- Motor C++17 y OpenGL ES 3.0 en `juego/motor/`. La simulación se puede probar en Linux sin Android. La actividad Java, el manifiesto y los recursos están en `juego/android/`. Los scripts viven en `juego/tools/` y las pruebas en `juego/tests/`.
- Aplica `juego/.clang-format` al C++. Mantén las reglas de carrera separadas del dibujo y los datos de pista compartidos por física, mapa y cámara.
- Diseña contenido original. Actualiza la documentación de procedencia de las referencias geográficas y de los recursos con licencia. Conserva el aviso OFL de Inter Display.
- Mantén el APK autónomo, sin permisos, red, anuncios, compras ni cuentas. Todas las combinaciones y pistas se pueden elegir desde el principio. Las ventajas jugables dependen del vehículo, nunca de premios.
- Preserva las partidas y récords entre versiones. Valida longitudes, índices y rangos al leer datos. Las interrupciones de Android deben pausar la carrera y cancelar los toques activos.
- La clave de esta aplicación se genera localmente en `.firma/`. Es privada. No la añadas a Git ni la distribuyas, borres o reemplaces. No utilices claves ni modifiques archivos de Isla Turbo.
- Deja `build/`, `.cache/`, el APK, el vídeo y el PDF fuera de Git. Las capturas seleccionadas de la guía sí se versionan.

## Comprobaciones

Ejecuta desde la raíz de este repositorio:

```bash
juego/tools/host.sh prueba && build/host/prueba
juego/tools/host.sh capturas && build/host/capturas
juego/tools/sanitizar.sh
juego/tools/compilar.sh
juego/tools/validar.sh
```

Al cambiar una regla añade una prueba y actualiza la guía relevante. Al cambiar una pista o un modelo revisa las capturas en carrera y en los menús. Para cada entrega verifica la versión del manifiesto, las cuatro ABI, la alineación a 16 KiB, los símbolos JNI, la firma y la ausencia de permisos. Distingue las mediciones del emulador y del motor en Linux de las de un teléfono físico.
