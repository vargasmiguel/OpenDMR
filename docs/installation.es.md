# Guía de instalación de OpenDMR

Cómo cambiar el firmware original del **Baofeng DM-32 / DM-32UV** por OpenDMR, actualizarlo después y volver al original. English: [installation.en.md](installation.en.md). Para usar el radio: el [manual de usuario](manual.es.md).

> **Pascal se instala desde el CPS, sin escribir comandos**: mira el [manual de Pascal](manual-complementos/README.md).
> Esta guía es la de OpenDMR, con las herramientas de línea de comandos: sirve para su propia versión, para desarrollar y para reparar.

> ⚠️ **Escribir el firmware puede dejar el radio inservible. Lo haces bajo tu propio riesgo.**
> **El primer paso tiene que ser la copia de seguridad**: la memoria de datos guarda **la calibración de transmisión y recepción de este radio**, que no se puede recuperar de otro.
> Con la copia todo se puede devolver, incluso después de una escritura fallida: el chip tiene un programa de arranque en ROM, así que una memoria de programa dañada siempre se puede volver a escribir.

## Contenido

1. [Qué necesitas](#1-qué-necesitas)
2. [Copia de seguridad (obligatoria)](#2-copia-de-seguridad-obligatoria)
3. [Escribir el firmware](#3-escribir-el-firmware)
4. [Primer arranque](#4-primer-arranque)
5. [Escribir los canales](#5-escribir-los-canales)
6. [Actualizar](#6-actualizar)
7. [Volver al firmware original](#7-volver-al-firmware-original)
8. [Problemas y soluciones](#8-problemas-y-soluciones)

---

## 1. Qué necesitas

### La versión

Descarga **`OpenDMR-<versión>.zip`** de la página de versiones y descomprímelo en una carpeta. Todos los comandos de abajo se ejecutan en esa carpeta. Trae:

| Archivo | Para qué |
|---|---|
| `opendmr.bin` | El firmware |
| `opendmr_BFUV32.bin` | El mismo firmware con el encabezado del modo de actualización original (solo para casos especiales, como en [7](#7-volver-al-firmware-original)) |
| `opendmr_data.bin` | Los datos del firmware: las voces digitales y las letras con tilde. Van en 0x200000 de la memoria de datos y se escriben junto con `opendmr.bin` |
| `tools/backup/dm32_dump.py`, `tools/backup/dumper/dumper.bin` | Copia y escritura por el programa de arranque del chip |
| `tools/fonts/ttf/RobotoCondensed-VF.ttf` | La letra que usa esa herramienta en la pantalla del radio |
| `tools/debug/fw_update.py`, `tools/debug/updater/updater.bin` | Actualizaciones, con OpenDMR funcionando en el radio |
| `tools/debug/pin_wipe.py` | Borra un PIN de encendido o de bloqueo olvidado (radio apagado, ejecutar, encender antes de 30 s; los canales y ajustes se conservan) |
| `tools/ids/id_db.py` | Crea y escribe la base de datos de ID de DMR con lugares |
| `tools/common/cable_speed.py` | La velocidad del cable (`--baud`) que comparten estas herramientas |
| `docs/manual.en.md`, `docs/manual.es.md`, `docs/manual/` | Manual de usuario |
| `opendmr-cps.html` | Nuestro programa para los canales (OpenDMR CPS): doble clic y se abre en Chrome o Edge; ver [5](#5-escribir-los-canales) |
| `docs/installation.en.md`, `docs/installation.es.md`, `README.md`, `README.en.md` | Esta guía y la presentación del proyecto |
| `licences/` | Las licencias OFL de las letras (Roboto Condensed, Noto Sans SC) |
| `VERSION.txt` | Versión, commit de git y hora de empaquetado |

Aparte se descarga **`SHA256SUMS.txt`**, con las sumas de comprobación (se comprueban con `certutil -hashfile OpenDMR-<versión>.zip SHA256`).

Para los canales usa **OpenDMR CPS** (`opendmr-cps.html`, dentro de la versión y también suelto en su página) o el **CPS de OpenGD77** (no viene incluido: descárgalo de <https://www.opengd77.com/>, una versión con DM32/UV008; probado con E2026.07.13.01). Ver [5](#5-escribir-los-canales).

### Computador

- Windows 10 u 11.
- **Python 3** (<https://www.python.org/downloads/>; marca "Add python.exe to PATH" en el instalador). Después, en PowerShell:

  ```powershell
  py -m pip install pyserial pillow
  ```

  (pillow es opcional: con él, la pantalla del radio muestra texto además del avance.)

### Cable de programación

- El cable CH340 que viene con el radio sirve; uno FTDI (por ejemplo, BTECH PC03) es más confiable.
- Al conectarlo, el Administrador de dispositivos → Puertos (COM y LPT) muestra su puerto COM. Los comandos de abajo dicen `COM6`: usa el tuyo. Si Windows no tiene el controlador CH340, instálalo.
- Mete el conector hasta el fondo: la entrada del DM-32 es dura, y si no queda bien metido no hay comunicación.

### Batería

Cárgala por completo antes. Todo el trabajo, casi todo la copia, toma unos 40 minutos.

---

## 2. Copia de seguridad (obligatoria)

El DM-32 tiene dos memorias flash:

| Memoria | Contenido | Tiempo de copia |
|---|---|---|
| De programa (25Q08 o 25Q16, 1 a 2 MB) | Programa de arranque y firmware original | Alrededor de 1 minuto |
| De datos (25Q128, 16 MB) | Canales originales, letras, voces y **calibración** | Alrededor de 13 minutos |

**Lee cada memoria dos veces**: una copia solo es confiable si las dos lecturas son iguales.

Cada vez se hace igual:

1. **Apaga el radio** y conecta el cable.
2. Ejecuta el comando; dirá `switch the radio on now (within 30 s)`, es decir, "enciende el radio ahora, antes de 30 s".
3. **Enciende el radio antes de 30 s, sin presionar ninguna tecla.** Es normal ver la pantalla negra o con el avance, y el LED apagado.
4. Espera a que el comando termine (muestra los bytes y los segundos) y **apaga el radio** antes del siguiente.

```powershell
mkdir backup
py -u tools\backup\dm32_dump.py COM6 program backup\program-1.bin
py -u tools\backup\dm32_dump.py COM6 program backup\program-2.bin
py -u tools\backup\dm32_dump.py COM6 data    backup\data-1.bin
py -u tools\backup\dm32_dump.py COM6 data    backup\data-2.bin
```

Compara las dos lecturas:

```powershell
fc.exe /b backup\program-1.bin backup\program-2.bin
fc.exe /b backup\data-1.bin backup\data-2.bin
```

Las dos veces debe decir que **no se han encontrado diferencias** ("FC: no differences encountered" en inglés). Si no, vuelve a leer hasta tener dos lecturas iguales.

Guarda la carpeta `backup` en un lugar seguro (la nube, una memoria USB) y **anota en ella el número de serie del radio**: cada copia sirve solo para su propio radio.

---

## 3. Escribir el firmware

Como en la copia: radio apagado, ejecuta el comando, enciende antes de 30 s, sin teclas. `--write` escribe solo los sectores de 4 KB que difieren del archivo, vuelve a leer cada uno y al final compara todo otra vez.

```powershell
py -u tools\backup\dm32_dump.py COM6 program opendmr.bin --write --start 0xC000
```

(El programa de arranque, por debajo de `0xC000`, no se toca nunca.) Debe terminar con `... sectors written, all ... the same as the file`. Apaga el radio.

Después, los datos del firmware, de la misma forma:

```powershell
py -u tools\backup\dm32_dump.py COM6 data opendmr_data.bin --write --start 0x200000
```

Sin esos datos el radio arranca, pero los modos digitales no tienen voz ni transmiten (la pantalla muestra NO VOICE DATA).

---

## 4. Primer arranque

El radio arranca en la pantalla de canal, con los ajustes de fábrica del firmware y sin canales: los escribe el CPS en el paso siguiente.

Conviene hacer primero:

- **Idioma**: la tecla de menú (la izquierda, bajo la pantalla) abre el menú principal → Options → Language. Ahí se elige entre los idiomas escritos en el radio; el inglés está siempre.
- **Tu ID de DMR**: Options → General options → User DMR ID (o en el CPS).
- **Hora y fecha**: menú principal → About → Radio info → Time / Date (con señal de GPS, el reloj se pone solo).

Teclas y pantallas: el [manual de usuario](manual.es.md).

---

## 5. Escribir los canales

Sirve cualquiera de los dos programas; los canales son los mismos y se pueden combinar:

| | OpenDMR CPS (`opendmr-cps.html`) | CPS de OpenGD77 |
|---|---|---|
| Instalación | Ninguna: doble clic, en Chrome o Edge | Programa de Windows |
| Canales P25 y su NAC, AM / USB / LSB | Se editan | P25 aparece como DMR, y AM y los demás como analógicos: al editarlos se pierden |
| Ajustes del radio (potencias, luz, micrófono…) | Los lee y los escribe | No |
| Base de datos de ID de DMR (nombres de quien llama) | Todavía no | La escribe |

**OpenDMR CPS**:

1. Abre `opendmr-cps.html` en Chrome o Edge.
2. Enciende el radio **normalmente**, con OpenDMR, conecta el cable, presiona **Conectar** y elige el puerto del cable.
3. Lee el radio, edita y escribe. Al terminar de escribir, el radio se reinicia. Antes, guarda un archivo como respaldo.

**CPS de OpenGD77**:

1. Descárgalo de <https://www.opengd77.com/> (una versión con DM32/UV008; probado con E2026.07.13.01) e instálalo.
2. Ábrelo y elige **Radio type DM32/UV008**.
3. Enciende el radio **normalmente** y conecta el cable.
4. Primero **Read codeplug**; edita canales, zonas, contactos y listas de TG, y después **Write codeplug**.

Mientras lee o escribe, el radio muestra qué parte va y cuánto falta: no desconectes el cable.

- El CPS original y sus archivos **no sirven**: hay que hacer los canales de nuevo.
- El CPS de OpenGD77 también escribe la base de ID de DMR y los datos de satélites. No lee ni escribe los ajustes del radio: cámbialos en los menús o con OpenDMR CPS.

### Idiomas del radio

El firmware trae solo el inglés. Los demás idiomas son archivos que escribe el CPS: con el radio conectado, abre la página **Idiomas**, elige la carpeta donde están, marca los que quieras y presiona **Escribir en el radio**. Después se elige en el radio, en Options → Language. Pascal queda en inglés y español, y el español viene en la carpeta `idiomas` de su paquete.

---

## 6. Actualizar

Con OpenDMR funcionando, una versión nueva se instala con el radio encendido y el cable puesto, sin apagar nada:

```powershell
py tools\debug\fw_update.py opendmr.bin --port COM6
```

Solo se escriben los sectores que cambiaron (unos 65 s si son todos), la pantalla muestra el avance y al final el radio se reinicia. Los ajustes y canales se conservan. También se escribe `opendmr_data.bin`, de la misma carpeta.

La velocidad del cable se elige sola: la más rápida que funcionó la última vez en ese puerto. Si el cable no es confiable, indica una, por ejemplo `--baud 250000`; `--baud 115200` es la más lenta y segura. `id_db.py write` y `tools/lang/lang_tool.py` aceptan el mismo `--baud`.

Si vienes de la 0.7.0 o anterior, los idiomas y letras cambiaron de formato: después de actualizar, el radio queda en inglés hasta que los escribas una vez con el CPS (sección 5, Idiomas del radio). Haz lo mismo cuando una versión posterior cambie un idioma; lo que ya es igual no se vuelve a escribir.

Si `fw_update.py` falla o el radio no arranca, vuelve a escribir `opendmr.bin` como en la sección 3.

---

## 7. Volver al firmware original

Escribe la copia **de este mismo radio** (apagado, ejecutar, encender antes de 30 s):

```powershell
py -u tools\backup\dm32_dump.py COM6 program backup\program-1.bin --write
py -u tools\backup\dm32_dump.py COM6 data    backup\data-1.bin --write
```

`--write` cambia solo los sectores distintos. Con las dos memorias escritas, el radio queda exactamente como cuando hiciste la copia: firmware original, canales, voces y calibración.

Para devolver solo el firmware original y dejar la memoria de datos: mantén **PTT + SK1** mientras enciendes (el modo de actualización original) y escribe el firmware con el Firmware loader del CPS original.

Lo que OpenDMR escribió en la memoria de datos (letras, canales, ajustes y los datos del firmware desde 0x200000) se queda ahí, y parte de lo que usa el firmware original quedó reemplazado: sus letras y sus voces. Para devolverlo todo, escribe la copia de la memoria de datos.

Al revés, escribir `opendmr_BFUV32.bin` en el modo de actualización cambia solo el programa, no los datos: los modos digitales quedan sin voz y no transmiten hasta que `fw_update.py` (sección 6) los escriba.

---

## 8. Problemas y soluciones

**No pasa nada después de `switch the radio on now`, o sale un error**

- Empieza con el radio **apagado**, enciéndelo después del mensaje y no toques teclas mientras arranca.
- Si un radio con OpenDMR no se apaga con la perilla, **saca la batería** y vuelve a ponerla.
- Revisa el número de puerto COM y que el conector esté metido hasta el fondo.
- Prueba un cable con otro chip: el CH340 es delicado con los tiempos, y los FTDI van mejor.
- `py -u tools\backup\dm32_dump.py COM6 program --speedtest` muestra qué velocidades aguanta el cable. Si no es confiable, agrega `--baud 115200`: más lento, pero más estable.

**Se interrumpió una escritura**

No pasa nada: ejecuta otra vez el mismo comando. Solo se escriben los sectores distintos, y los ya hechos se quedan. El programa de arranque está en el chip, así que una memoria de programa dañada siempre se puede volver a escribir.

**Los textos del radio salen como "??"**

Hay que volver a escribir el archivo del idioma con el CPS (sección 5, Idiomas del radio).

**Qué versión tiene el radio**

Menú principal → About → Firmware info: la primera línea es la versión (el commit de git) y luego la hora en que se compiló.

**Cuánto tiempo guardar la copia**

Para siempre. Su calibración se midió en este radio en la fábrica: sin ella, ni la potencia ni el receptor quedan exactos.
