# Complementos instalables

**Español** · [English](addons.en.md)

Un complemento es un programa que no va dentro del firmware: se instala por cable en la memoria de datos, aparece en **Herramientas → Complementos** y solo ocupa RAM mientras está abierto. Cada quien instala los que quiere. 

Con imágenes, paso a paso: [manual](manual-complementos/README.md), también [en PDF](manual-complementos/OpenDMR-Complementos-manual.pdf).

**Estado:** instalado y funcionando en una radio; no todas las funciones se han probado en ella.

## Qué hay

| Complemento | Id | Memoria de datos | RAM abierto | Dónde se usa |
|---|---|---|---|---|
| Satélites | `satellites` | 12,8 KB | 17,6 KB | Complementos, o su tecla rápida |
| SSTV | `sstv` | 20,4 KB | 55,4 KB | Complementos; ▲ en el pase de un satélite FM |
| TETRA | `tetra` | 30,1 KB | 59,0 KB | Al poner un canal o VFO en TETRA |
| ACARS | `acars` | 10,3 KB | 17,9 KB | Complementos |
| Copiar frecuencia | `freqcopy` | 3,7 KB | 3,8 KB | Complementos |
| Espectro | `spectrum` | 15,4 KB | 15,7 KB | Complementos |
| APRS con QR | `aprsqr` | 6,6 KB | 7,8 KB | Página de una estación APRS, y la propia en GPS |
| Hotspot | `hotspot` | 13,0 KB | 18,8 KB | Al conectar MMDVM o BlueDV por el cable |
| Tetris, Snake, Pac-Man | `tetris`, `snake`, `pacman` | 4 a 6 KB | 4 a 6 KB | Complementos |

Todos juntos caben en el almacén de 256 KB. En el firmware quedan FM y las voces digitales (DMR, P25, NXDN, M17, YSF con WIRES-X, D-STAR), el resto de APRS, scan, dual watch, GPS, mensajes (SMS) y detectar un hotspot en el cable. Si falta el complemento de una función, la radio lo dice en pantalla.

Hay dos clases:

- **Los juegos** usan solo la tabla de funciones del firmware: siguen sirviendo después de actualizarlo.
- **Los demás** están enlazados contra un firmware exacto. Al cambiarlo hay que instalar los de esa compilación; la radio rechaza los de otra y lo avisa. La página del CPS graba firmware y complementos juntos.

## Usarlos

Lo más simple es la página **Complementos** del CPS (`opendmr-cps.html`): se marcan los que se quieren y un botón graba el firmware y los instala. Desde la línea de comandos:

```
python tools/addons/addon_tool.py COM23 list
python tools/addons/addon_tool.py COM23 backup almacen.bin
python tools/addons/addon_tool.py COM23 install addons/tetris.mod addons/satellites.mod
python tools/addons/addon_tool.py COM23 remove tetris
```

En Mac o Linux el puerto es algo como `/dev/cu.usbserial-…` o `/dev/ttyUSB0`. Hace falta `pyserial`. Instalar otra versión reemplaza la anterior; si el cable se corta a mitad, queda la que había (salvo que no quepan las dos a la vez: entonces hay que instalarlo de nuevo).

Antes de instalar el primero, guarde una copia completa de la radio y `backup` del almacén. Si en el almacén hay datos que no son complementos, `install` se detiene y no escribe nada; con `--force` escribe encima.

Mientras un complemento está abierto:

- **La mayoría** ocupa una zona de RAM propia y los receptores siguen funcionando.
- **SSTV y TETRA** ocupan la RAM de los receptores digitales. SSTV trabaja solo en canales FM.
- En los juegos el **PTT** no transmite.
- Si algo se le pone encima (la CPS, el hotspot, un aviso a pantalla completa), se descarga; al volver, empieza de nuevo.

SSTV envía la imagen recibida que se está viendo, o una cargada desde la página **SSTV** del CPS, que también guarda en el computador las recibidas. Por línea de comandos: `python tools/sstv/sstv_slot.py put COM23 PD120 foto.jpg` (necesita `numpy`, `pillow` y `pyserial`). Las imágenes recibidas usan la memoria de datos desde 0x300000: caben unas 14 en Robot 36 o 2 en PD120, y al llenarse se reemplaza la más vieja.

## Espectro

Arriba, el nivel de cada frecuencia alrededor del centro; debajo, la cascada, una fila por pasada. Solo recibe. Se ha probado en una radio real con otra muy cerca: aun así, un transmisor a pocos metros puede saturar el receptor y dejar por un momento puntos altos que no son señales.

- **Perilla:** mueve el centro (con una tecla lateral sostenida, de a un punto). Los **números** escriben una frecuencia.
- **◀ ▶:** ancho, de 275 kHz a 2,75 MHz. **▲ ▼:** umbral, de 4 a 100 dB sobre el ruido; sostenida, de a 5. En lo más alto nada abre y se ve todo el espectro: al bajar la línea hasta la cresta de una señal, abre esa. La gráfica tiene la misma escala, en dB sobre el ruido, y ni ella ni los colores cambian con el umbral.
- **#:** cambia entre **Escucha auto** (termina la pasada, elige la señal más fuerte, la confirma con tres pasadas cortas a su alrededor, abre el audio y sigue al terminar la espera) y **Solo marcar**.
- **\*:** salta esa frecuencia hasta apagar la radio; sostenida, para siempre. Es la misma lista del scan de VFO.
- **PTT:** no transmite. Abre **Solo escucha**, una ventana que se queda en esa frecuencia. Otra vez PTT, o volver, y sigue el barrido.
- **0:** pausa. **Tecla de menú:** opciones.

La radio tiene un solo receptor: mide una frecuencia a la vez (110 puntos en 1,1 s) y mientras barre no hay audio. Mientras escucha, la cascada sigue con el nivel de esa frecuencia y deja el resto como se midió por última vez; la opción **Repaso** repite cada tantos segundos las tres pasadas cortas (**Pico**, corta el audio un tercio de segundo; de fábrica, cada 5 s) o mide el ancho completo (**Todo**, más de medio segundo). Entre que empieza una transmisión y se abre el audio pasan de 1 a 4 segundos. El difuminado a los lados de una señal es solo dibujo: no cuenta para el umbral. Un transmisor muy cercano entra con fuerza en varios puntos seguidos: las pasadas cortas se hacen entonces sin el amplificador de entrada, subiendo y bajando. El centro se calcula por los dos lados de la señal, que en FM caen igual, y no por la parte alta, que es plana. Estas pasadas van siempre de 5 en 5 kHz, sin importar el ancho, y también dan la frecuencia en **Solo marcar**. Si aparece de golpe una señal fuerte, los puntos anteriores a ella se vuelven a leer antes de darlos por buenos, y al terminar la transmisión se borra lo que había subido. Se oyen FM y, en banda aérea, AM. `src/services/spectrum.c` tiene el ruido, el umbral y la cascada, sin radio ni pantalla (`tools/spectrum/test_spectrum.c` lo prueba en el computador); `src/app/spectrum_screen.c`, la pantalla y el receptor.

## Cómo funciona

| Pieza | Dónde |
|---|---|
| Lo que acuerdan firmware y complemento: archivo y tabla de funciones | `addons/sdk/addon_api.h` |
| Buscar, comprobar y cargar | `src/services/addon.c` |
| Menú, y la pantalla que lo ejecuta | `src/app/addon_screen.c` |
| Los enlazados contra el firmware | `src/modules/` (`modules.mk`, un `.c` y un `.ld` por cada uno) |
| Préstamo de la RAM grande | `overlay_lend()` en `src/dmr/vocoder.c` |
| Compilar | `addons/Makefile`, `tools/addons/mkaddon.py` |
| Instalar y quitar | `tools/addons/addon_tool.py` |

**Almacén:** 256 KB de la memoria de datos, direcciones 0x4BF000 a 0x4FEFFF de la ventana (0xBBF000 en el chip), justo antes de la base de IDs DMR de OpenDMR. Cada `.mod` empieza en un sector de 4 KB; no hay directorio.

**RAM:** dos zonas, un complemento a la vez en cada una: 20.480 bytes desde 0x3F400, solo para complementos, y 76.580 bytes desde 0x44400, la zona donde se turnan los receptores digitales (SSTV y TETRA).

**Comprobaciones antes de ejecutar:** CRC de la cabecera y de la imagen (ya en la RAM), radio, dirección, versión de la tabla y tamaño. Eso detecta archivos dañados o equivocados, no malintencionados: un complemento tiene acceso a toda la radio, así que instale solo los de confianza.

## Hacer uno

Una carpeta en `addons/` con sus `.c` y un `addon.mk` (`NAME`, `VERSION`). El nombre de la carpeta es su id. `make -C addons` deja el `.mod` en `addons/build/dm32/`, con la misma cadena de compilación del firmware.

El código incluye solo `addon_api.h` y define `addon_main()`, que recibe la tabla y devuelve sus funciones: `enter`, `leave`, `handle` y `draw`. No llama a nada del firmware por fuera de la tabla. Por eso uno instalado sigue sirviendo después de actualizar el firmware, y el mismo código se puede compilar para otra radio.

La tabla solo crece por el final. Agregar una función sube `ADDON_API_MINOR`; un complemento que necesita una más nueva que la del firmware se rechaza con un mensaje.

**Icono.** El menú muestra los complementos como el principal, con iconos grandes. El de cada uno va en su `.mod`: `addon_icon` en `addon_api.h`, 40 × 40 píxeles, de un color que pone el tema. `python tools/addons/mkicon.py icono.png addons/<id>/icon.c` lo hace a partir de un PNG con transparencia (necesita Pillow). Sin él, sale el icono común. Los nuestros los dibuja `tools/image/mkicons.py`.

## Otra radio

- Un número en `ADDON_TARGET_x` y dos archivos en `addons/targets/`: `<radio>.mk` (compilador) y `<radio>.ld` (dirección y tamaño de la RAM).
- En su firmware: la misma tabla, un almacén y una zona de RAM. El complemento pregunta el tamaño de la pantalla (`width`, `height`, `top`, `bottom`).
- Los `.mod` son distintos por radio aunque el código sea el mismo; cada firmware rechaza los de otra. `addon_tool.py` conoce por ahora solo el DM-32.
- Tetris está dibujado para 240 × 320: en otra pantalla habría que ajustar sus medidas.

## Pruebas

`python -m pytest tests/firmware/test_addon.py`: el cargador sobre una memoria simulada, Tetris con teclas al azar, el formato y la herramienta de instalación con cortes, falta de espacio y archivos equivocados.
