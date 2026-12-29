# Complementos instalables

Un complemento es un programa que no va dentro del firmware: se instala por cable en la memoria de datos, aparece en **Herramientas → Complementos** y solo ocupa RAM mientras está abierto. Cada quien instala los que quiere. El primero es Tetris (`addons/tetris`).

**Estado: prototipo.** Compila y pasa las pruebas en el PC; todavía no se ha probado en una radio.

## Usarlos

```
python tools/addons/addon_tool.py COM23 list
python tools/addons/addon_tool.py COM23 backup almacen.bin
python tools/addons/addon_tool.py COM23 install addons/build/dm32/tetris.mod
python tools/addons/addon_tool.py COM23 remove tetris
```

En Mac o Linux el puerto es algo como `/dev/cu.usbserial-…` o `/dev/ttyUSB0`. Hace falta `pyserial`. Instalar otra versión reemplaza la anterior; si el cable se corta a mitad, queda la que había (salvo que no quepan las dos a la vez: entonces hay que instalarlo de nuevo).

Antes de instalar el primero, guarde una copia completa de la radio y `backup` del almacén. Si en el almacén hay datos que no son complementos, `install` se detiene y no escribe nada; con `--force` escribe encima.

Mientras un complemento está abierto:

- En un canal **FM** se sigue oyendo la radio, sin lo que agrega el procesador: recepción APRS, reducción de ruido, graves y agudos, DTMF.
- En un canal de **cualquier otro modo** (DMR, YSF, P25, NXDN, M17, D-STAR, AM, SSB…) la radio **no recibe** hasta salir: el complemento usa la misma RAM que esos receptores. Tampoco llegan SMS ni APRS por DMR, ni salen balizas.
- El **PTT** no transmite.
- Si algo se le pone encima (la CPS, el hotspot, un aviso a pantalla completa), se descarga; al volver, empieza de nuevo.

## Cómo funciona

| Pieza | Dónde |
|---|---|
| Lo que acuerdan firmware y complemento: archivo y tabla de funciones | `addons/sdk/addon_api.h` |
| Buscar, comprobar y cargar | `src/services/addon.c` |
| Menú, y la pantalla que lo ejecuta | `src/app/addon_screen.c` |
| Préstamo de la RAM | `overlay_lend()` en `src/dmr/vocoder.c` |
| Compilar | `addons/Makefile`, `tools/addons/mkaddon.py` |
| Instalar y quitar | `tools/addons/addon_tool.py` |

**Almacén:** 256 KB de la memoria de datos, direcciones 0x4BF000 a 0x4FEFFF de la ventana (0xBBF000 en el chip), justo antes de la base de IDs DMR de OpenDMR. Una rama antigua de SSTV guardaba imágenes en esa zona. Cada `.mod` empieza en un sector de 4 KB; no hay directorio.

**RAM:** 76.580 bytes desde 0x44400, la zona donde se turnan los receptores digitales. Uno abierto a la vez.

**Comprobaciones antes de ejecutar:** CRC de la cabecera y de la imagen (ya en la RAM), radio, dirección, versión de la tabla y tamaño. Eso detecta archivos dañados o equivocados, no malintencionados: un complemento tiene acceso a toda la radio, así que instale solo los de confianza.

## Hacer uno

Una carpeta en `addons/` con sus `.c` y un `addon.mk` (`NAME`, `VERSION`). El nombre de la carpeta es su id. `make -C addons` deja el `.mod` en `addons/build/dm32/`, con la misma cadena de compilación del firmware.

El código incluye solo `addon_api.h` y define `addon_main()`, que recibe la tabla y devuelve sus funciones: `enter`, `leave`, `handle` y `draw`. No llama a nada del firmware por fuera de la tabla. Por eso uno instalado sigue sirviendo después de actualizar el firmware, y el mismo código se puede compilar para otra radio.

La tabla solo crece por el final. Agregar una función sube `ADDON_API_MINOR`; un complemento que necesita una más nueva que la del firmware se rechaza con un mensaje.

## Otra radio

- Un número en `ADDON_TARGET_x` y dos archivos en `addons/targets/`: `<radio>.mk` (compilador) y `<radio>.ld` (dirección y tamaño de la RAM).
- En su firmware: la misma tabla, un almacén y una zona de RAM. El complemento pregunta el tamaño de la pantalla (`width`, `height`, `top`, `bottom`).
- Los `.mod` son distintos por radio aunque el código sea el mismo; cada firmware rechaza los de otra. `addon_tool.py` conoce por ahora solo el DM-32.
- Tetris está dibujado para 240 × 320: en otra pantalla habría que ajustar sus medidas.

## Pruebas

`python -m pytest tests/firmware/test_addon.py`: el cargador sobre una memoria simulada, Tetris con teclas al azar, el formato y la herramienta de instalación con cortes, falta de espacio y archivos equivocados.
