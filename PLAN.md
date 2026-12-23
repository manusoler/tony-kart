# Tony Kart · Almería

## Acuerdo de diseño

Juego de karts 3D original para Android, en español, horizontal y para un jugador. Funciona sin red, cuentas, publicidad ni pagos. La entrega es privada. El código vive en Git local. La referencia gráfica y técnica es el proyecto del usuario Isla Turbo, con una aplicación y firma independientes.

- **Copa del Mar**. Zapillo y Nueva Almería, Cable Inglés y Estación, Puerto y San Telmo, Feria del Andarax y Estadio.
- **Copa de la Alcazaba**. Puerta Purchena y Plaza Vieja, Catedral y Almedina, La Chanca y Pescadería, Alcazaba y La Hoya.
- **Circuitos**. Trazados originales que condensan distancias. Cada zona se reconoce desde el kart por su relieve, su arquitectura y sus vistas. Incluir curvas, desniveles, saltos, atajos y puntos para adelantar.
- **Pilotos**. Tony, Bruno, Vega, Manu, Camu el camaleón, Gavi la gaviota, Pita e Indalín. Pita lleva hojas de agave y flores. Indalín lleva el arco del Indalo.
- **Garaje**. Kart clásico, buggy de playa, monoplaza, todoterreno, deportivo retro y lancha con ruedas. Las 48 combinaciones están disponibles de inicio. Girar el modelo 3D, comparar aceleración, velocidad y agarre. Las pinturas de premio son estéticas.
- **Modos**. Carrera rápida, campeonato por puntos en dos copas de cuatro pruebas y contrarreloj en solitario con fantasma del mejor tiempo. Tres vueltas, unos dos o tres minutos por carrera, siete oponentes en competición, tres dificultades.
- **Conducción**. Aceleración automática de serie y gas manual opcional, ayuda de giro regulable, botones multitáctiles de dirección, freno, derrape y objeto. Iniciación breve que se puede saltar. Cámara trasera, animación de ruedas, pilotos, saltos y victorias.
- **Objetos**. Turbo de levante, escudo solar, tomate teledirigido, charco de aceite, onda de bocina y rebufo magnético. Reparto según posición, protección tras un impacto. Contrarreloj limpio.
- **Progreso local**. Preferencias, trofeos, pinturas, récords, fantasmas y campeonato guardado entre carreras.
- **Presentación**. Escenarios tridimensionales de colores vivos, música y efectos originales. Menús legibles y guía en español.

## Secuencia de trabajo y criterios de aceptación

1. Inicializar Git, documentar decisiones y separar firma privada de fuentes. Adaptar utilidades gráficas y herramientas locales del proyecto de referencia.
2. Probar el bucle de carrera con física, vueltas, contactos, mandos, ayudas, derrape, saltos y rivales. Cada trazado tiene que admitir una carrera completa y un contrarreloj.
3. Construir los ocho escenarios, sus hitos, rutas y atajos. Inspeccionar imágenes a la altura de la cámara del jugador. Dejar constancia de las referencias geográficas y las licencias.
4. Crear los vehículos, pilotos y poses animadas. Construir portada, garaje, selección de pista, tutorial, pantalla de carrera, pausa y resultados.
5. Conectar los tres modos, poderes, audio y guardado. Ensayar copas completas con reanudación, partidas de récord y reproducción de fantasmas.
6. Comprobar controles y gráficos en varios formatos, integridad de memoria, compilación del APK para cuatro arquitecturas, firma, manifiesto, alineación y arranque en Android en la medida que permita el entorno. Producir guía, vídeo y documentación de entrega con las limitaciones observadas.

## Entrega 1.0.0

Las seis etapas se han implementado. El [informe de pruebas](juego/PRUEBAS.md) recoge la comprobación de cada parte, el entorno utilizado y los límites de la validación. La [portada](README.md) incluye las instrucciones de instalación y la [guía del jugador](juego/GUIA.md) contiene los ocho mapas. El [manual técnico](juego/README.md) explica cómo reproducir la compilación, el manual ilustrado y las dos grabaciones.
