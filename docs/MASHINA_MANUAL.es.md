# MASHINA DRUMS — Manual de usuario

Firmware dedicado a la percusión y al finger drumming en el M-VAVE FM1. Cuatro pistas MIDI, 16 pads por pista y dos capas independientes por pad. Sin secuenciador de canciones ni sintetizadores melódicos.

**Estado:** versión preliminar con funciones completas. Compilación y pruebas del emulador aprobadas; faltan la validación física, los kits de fábrica definitivos y el instalador público. No uses el instalador del sintetizador MASHINA original para DRUMS.

## 1. Inicio y controles

Conectá un controlador MIDI por TRS o USB MIDI mediante un host. Las notas corresponden a asignaciones exactas, sin repetición por octavas. Al iniciar se abre GLO → MIXER. ALGORITHM elige pista, K1 RX canal 1–16 o ANY, K2 volumen y K3 panorama. Las pistas con el mismo canal pueden sonar juntas. El círculo indica actividad MIDI.

En las páginas de pads, PRESET elige pad 1–16, ALGORITHM capa A/B, SELECT página y K1–K4 editan las tarjetas. Se puede editar una capa apagada. HOME abre/cierra el menú de sistema; GLO + OCT− es pánico.

| Botón | Función |
| --- | --- |
| SEL | Nota, pad, motor y sonido |
| EDIT | Parámetros del motor |
| ENV | Mezcla, velocidad y articulación |
| FX | Envíos de capa y efectos compartidos |
| LFO | Modulación de capa |
| ARP | HUMANIZE y ALTERNATE |
| SEQ | Pertenencia a bancos |
| PLAY | Cambio de banco en directo |
| REC | Macros CC y recuperación de secciones |
| GLO | Mezclador y ajustes globales |
| SAVE | Kits, proyectos y estado actual |
| HOME | Menú de sistema |

## 2. Crear un kit

SEL → PAD MAP: K1 MIDI NOTE 0–127, K2 PAD ON (ambas capas), K3 ENGINE, K4 SOUND de la capa. Varios pads pueden compartir una nota. ENV → MIX: K1 LAYER ON, K2 LEVEL 0–127, K3 PAN −64 a +64, K4 PITCH ±24 semitonos. Un banco no habilita capas o pads apagados.

Cada capa puede usar cualquiera de los seis motores. EDIT muestra sus parámetros; SELECT cambia de página.

| Motor | Sonidos |
| --- | --- |
| DRUM-X | 8 electrónicos; morph, afinación, tono, decay, ruido, FM y filtros |
| DRUM-LAB | 12 sintéticos; pitch, sweep, body, snap, noise, tone, drive, wires, weight, metal |
| DRUM-AC | 12 de estilo acústico; tune, damp, body, hit, wires, bright, metal, ring |
| DRUM-IND | 12 industriales; grain, decay, weight, strike, motion, air, crunch, tail |
| DRUM-808 | 16 sonidos electrónicos clásicos |
| DRUM-909 | 16 sonidos clásicos, incluidos platos |

Los dos clásicos ofrecen TUNE, DECAY, ATTACK, TONE, BODY, SNAP, DRIVE y GRAIN. No importan muestras de usuario.

## 3. Velocidad, tiempo y articulación

ENV → VELOCITY: K1 VEL MIN, K2 VEL MAX (1–127 inclusive), K3 CURVE (LINEAR, SOFT, HARD, FIXED), K4 OFFSET (0–100 ms por capa). Las zonas superpuestas permiten capas; las separadas seleccionan sonidos por intensidad. El retardo de pista (0–50 ms) se suma.

ENV → PERFORMANCE: K1 CHOKE (OFF o grupo 1–7 por pad/pista), K2 RETRIGGER (OVERLAP/RESTART por pad), K3 V>S (0–127, cambio tímbrico según velocidad por capa), K4 CHANNEL (ANY o 1–16 por pad, además del RX de pista). CHOKE corta golpes previos del grupo; RESTART retira golpes previos del mismo pad.

## 4. Modulación y variaciones en directo

LFO → MODULATION: K1 DESTINATION (LEVEL, PAN, PITCH, TONE, DIST, CHORUS, DELAY, REVERB), K2 WAVE / MODE (seno, triángulo, cuadrada, sierra, aleatoria; FREE o TRIG), K3 RATE 0,1–16 Hz, K4 DEPTH OFF–100%. FREE no depende del golpe; TRIG reinicia al sonar. En 808/909 PITCH se aplica al inicio; los otros destinos modulan durante el sonido.

ARP → HUMANIZE 1/2: K1 ON/OFF, K2 DEPTH 1–100%, K3 TARGET (ALL, PITCH, VELOCITY, TIMING, TONE). Variación independiente por golpe sin modificar el kit. Al 100%: aproximadamente ±1 semitono, ±20% de velocidad, 0–20 ms adicionales y ±32 unidades de tono. Las zonas usan velocidad original. Por defecto OFF, 25%.

ARP → ALTERNATE 2/2: K1 HIT 1 A, K2 HIT 1 B, K3 HIT 2 A, K4 HIT 2 B, 0–100% de ganancia original. Todos al 100% por defecto. 100/0 y 0/100 alternan capas; 100/25 y 25/100 alternan mezclas. Es por pad, no por capa seleccionada. Cada pad tiene su contador, reiniciado al cargar kit/proyecto. Cero omite la capa; un golpe silencioso puede avanzar el contador.

SEQ → BANK MODE: K1 MODE, K2 BANK A, K3 BANK B ON/OFF por capa. MODE OFF ignora bancos; MODE ON limita a los bancos habilitados. PLAY activa sin seleccionar banco; OCT− selecciona A, OCT+ B; solo se ilumina el OCT elegido. PLAY OFF vuelve al sonido original. Cambian las cuatro pistas; se respetan capas apagadas y zonas. Las voces silenciadas se atenúan o se cancelan si están pendientes. Pertenencias guardadas en kit; PLAY OFF al arrancar. SAVE, REC y diálogos conservan sus atajos.

## 5. Mezclador, efectos y conexión

GLO tiene MIXER (RX, LEVEL, PAN, actividad), PAD MIXER (16 niveles, grupos de cuatro con ALGORITHM), TUNING (±36 semitonos, ±50 cents, 0–50 ms), SENDS (chorus, delay, reverb, dist), EQ (tres bandas ±15 dB y ON/OFF), SYSTEM (carga, CPU, voces), BLUETOOTH. Polifonía dinámica compartida; reducí la carga si hay cortes.

FX → PAD FX ajusta chorus, delay, reverb, dist por capa 0–100%. Las demás páginas editan procesadores compartidos. SELECT cambia página; ALGORITHM cambia grupo de efectos.

GLO → BLUETOOTH admite hasta dos controladores: K1 RADIO, K2 SCAN, ALGORITHM elige dispositivo, K4 derecha conecta/izquierda desconecta. Esperá LINKED. También se puede usar MIDI cableado. La conexión física y reconexión requieren validación DRUMS; el emulador simula Bluetooth.

## 6. Macros MIDI y recuperación

REC corto abre/cierra 32 macros CC. OCT+ prepara captura; enviá CC, navegá a un parámetro compatible y girá su control. SELECT elige macro, ALGORITHM activa/desactiva, K1 continuo/conmutador, K2/K3 límites, K4 inversión. OCT− solicita borrar, OCT+ confirma, OCT− cancela. Macros guardadas con proyecto y estado actual.

Mantené REC para Live Recall: FX, SEL, ENV, LFO recuperan A, B, C, D del proyecto seleccionado. Mantené REC otra vez para salir. Una sección vacía puede silenciar hasta recuperar una válida.

## 7. Kits, proyectos y Web Library

32 USER (001–032), 32 LIBRARY (033–064), ocho proyectos A–D. Kit: 16 pads × dos capas con todos sus parámetros. Una sección referencia de uno a cuatro kits guardados y conserva mezcla, efectos y macros. Reemplazar un kit compartido cambia todas sus secciones.

SAVE → USER: ALGORITHM pista, PRESET/K1 posición, K2 LOAD, K3 ERASE, K4 SAVE; OCT+ confirma. Seguí confirmación y nombre: SELECT/ALGORITHM cursor, PRESET/K carácter, OCT+ acepta, OCT− cancela. SAVE → PRESETS recorre ambos bancos; K3 LOAD y OCT+. Los kits editados se guardan en USER desde el panel.

SAVE → PROJECTS elige proyecto/sección; SECTIONS elige A–D. K3 LOAD, K4 SAVE y OCT+. Guardá primero cada kit que quieras incluir en USER. Las pistas sin asignar quedan en silencio al cargar; guardá los cambios de los kits asignados antes de guardar la sección. TOOLS guarda/restaura el estado actual. HOME → CONTROLS → RESTORE LAST (ON por defecto) carga al arrancar la última instantánea guardada con SAVE ALL. OFF arranca con los valores iniciales; LOAD ALL sigue disponible. La pantalla no se suspende.

HOME → CONTROLS → AUDIO OUT (K2) selecciona STEREO (por defecto) o MONO. MONO combina ambos canales al 50 % y envía la misma señal a las dos salidas analógicas. El audio USB sigue en estéreo. El ajuste se guarda globalmente, independientemente de kits y proyectos. El brillo LED es fijo en HIGH.

El protocolo Web Library de DRUMS permite kits, secciones y estado actual con verificación y protección de referencias. El gestor final y la colección de fábrica aún no están publicados. No uses el gestor MASHINA de 96 LIBRARY ni su Web Editor: son incompatibles. USB sirve para transferencias; Bluetooth para tocar. Hacé copia antes de cambiar firmware. Una captura de estado no incluye emparejamientos Bluetooth ni todos los ajustes de sistema.

## 8. Emulador e instalación

Descargá el artefacto del emulador en GitHub Actions de esta rama, extraé, serví la carpeta por HTTP (python -m http.server 8000) y abrí localhost:8000. Switch on; usá prueba MIDI o controlador. Exportá datos antes de cambiar versión. Separá las copias DRUMS y MASHINA. Todavía no hay instalador físico público.

## 9. Créditos

MASHINA DRUMS de Misha Mashina, basado en JIANT de Juan Ignacio Antonucci (Juan Jiant) y Felucca de Hügelton Instruments. Motores clásicos adaptados de X0X de Charles Vestal; Bluetooth MIDI basado en Melodee / Optimist. GPL-3.0-only; se conservan las licencias y créditos originales.

**Reloj de CPU:** Las instalaciones nuevas usan 320 MHz. La opción de 360 MHz puede ser inestable en algunas unidades FM1, especialmente con dos núcleos y Bluetooth. Si se producen fallos, use 320 MHz o un núcleo. Se conservan las preferencias guardadas; el cambio requiere apagar y encender el dispositivo. Se mantiene la recuperación automática con un núcleo.
