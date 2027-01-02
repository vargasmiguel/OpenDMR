<img src="docs/pascal/portada.png" alt="Pascal, un Boston terrier con arnés verde militar, junto a un Baofeng DM-32">

# Pascal, firmware para el Baofeng DM-32

[English](README.en.md) · **[Manual con imágenes](docs/manual-complementos/README.md)** · **[Descargar](https://github.com/vargasmiguel/OpenDMR/releases/latest/download/OpenDMR-Complementos.zip)** · [CPS](https://github.com/vargasmiguel/opendmr-cps/tree/complementos)

Firmware abierto para el **Baofeng DM-32 / DM-32UV** al que se le ponen y quitan funciones por el cable, sin compilar nada. Cada función aparte es un **complemento**: se guarda en la memoria de datos del radio y ocupa RAM solo mientras está abierta. Instalas las que usas.

Pascal es la versión de HJ6MVV de [OpenDMR](https://github.com/va3bpf/OpenDMR), de VA3BPF, y parte de su versión Peperina, de Pablo, LU8HPA. Se llama así por un Boston terrier.

<p align="center">
  <img src="docs/manual-complementos/img/boot.png" width="200" alt="Pantalla de inicio: Pascal, HJ6MVV, VA3BPF, LU8HPA">
  <img src="docs/manual-complementos/img/main.png" width="200" alt="Menú principal con el tema Pascal Noche">
  <img src="docs/manual-complementos/img/addons1.png" width="200" alt="El menú de complementos">
  <img src="docs/manual-complementos/img/sat-pass.png" width="200" alt="Un pase de satélite">
</p>
<p align="center">
  <img src="docs/manual-complementos/img/main-dia.png" width="200" alt="Menú principal con el tema Pascal Día">
  <img src="docs/manual-complementos/img/sstv-rx.png" width="200" alt="Recibiendo una imagen de SSTV">
  <img src="docs/manual-complementos/img/aprs-qr.png" width="200" alt="Una estación APRS en código QR">
  <img src="docs/manual-complementos/img/tetris.png" width="200" alt="Tetris">
</p>

| Siempre en el firmware | Complementos |
|---|---|
| FM, DMR, P25, NXDN, M17, YSF con WIRES-X y D-STAR; canales, VFO, scan, dual watch, contactos, radio FM, GPS, APRS, mensajes (SMS), VOX, temas | Satélites, SSTV, Espectro con cascada, ACARS, TETRA, hotspot por cable, Copiar frecuencia, APRS QR, Tetris, Snake y Pac-Man |

El radio, el CPS y los documentos están en **español e inglés**. Los documentos para desarrolladores están solo en inglés.

> ⚠️ **Instalar un firmware puede dejar el radio inservible; lo haces bajo tu propio riesgo. Antes de instalar cualquier cosa, copia las dos memorias** (lo hace el CPS, en la página Flasher). La copia guarda **la calibración de transmisión y recepción de este radio**, que no se puede recuperar de otro.
>
> Las dos primeras versiones se instalaron y funcionaron en un radio real, sin probar función por función. Las siguientes, entre ellas la primera con el nombre Pascal, todavía no han pasado por uno.

## Instalar

1. Descarga [OpenDMR-Complementos.zip](https://github.com/vargasmiguel/OpenDMR/releases/latest/download/OpenDMR-Complementos.zip) y descomprímelo.
2. Abre `opendmr-cps.html` con Chrome o Edge, conecta el radio con su cable y presiona **Abrir** en el DM-32.
3. Haz la copia de seguridad en **Flasher**.
4. En **Complementos**, marca lo que quieras y presiona el botón de instalar. El CPS descarga solo la última versión publicada; sin internet, elige la carpeta descomprimida.

Cada paso, con imágenes: [manual](docs/manual-complementos/README.md), también [en PDF](docs/manual-complementos/OpenDMR-Complementos-manual.pdf).

<p align="center">
  <img src="docs/manual-complementos/img/cps-inicio.png" width="760" alt="La pantalla de inicio de Pascal CPS">
</p>

---

## Qué hay en el repositorio

| Carpeta | Contenido |
|---|---|
| `src/` | El código del firmware (se compila con `make`, más abajo) |
| `addons/` | Los complementos, una carpeta cada uno, que se compilan en archivos `.mod`. Cómo funcionan: [docs/addons.md](docs/addons.md) |
| `vocoder/` | Submódulo [va3bpf/dmr-vocoder](https://github.com/va3bpf/dmr-vocoder): el vocoder de DMR, compatible con AMBE+2 |
| `p25/` | Submódulo [va3bpf/p25-core](https://github.com/va3bpf/p25-core): el vocoder IMBE y las tramas de P25 fase 1. La parte del radio está en [docs/p25.md](docs/p25.md) |
| `ysf/`, `dstar/`, `nxdn/`, `m17/` | Estudio y herramientas de prueba de cada modo: [YSF](ysf/README.md), [D-STAR](dstar/README.md), [NXDN](nxdn/README.md) y [M17](m17/README.md) |
| `docs/` | [Manual de Pascal](docs/manual-complementos/README.md), [manual del firmware](docs/manual.es.md) e [instalación con comandos](docs/installation.es.md). Para desarrolladores, en inglés: [architecture.md](docs/architecture.md), [ui-design.md](docs/ui-design.md), [coding-style.md](docs/coding-style.md), [fd6818-registers.md](docs/fd6818-registers.md), [i18n.md](docs/i18n.md) |
| `tools/backup/` | `dm32_dump.py`: copia y escritura por el programa de arranque del chip |
| `tools/debug/` | Actualización por cable `fw_update.py`, comandos de depuración `dm32dbg.py`, capturas `fshot.py`, teclas simuladas `fkey.py` y otras |
| `tools/fonts/`, `tools/text/` | Conversión de letras, textos de la interfaz e idiomas |
| `tools/satellite/`, `tools/sstv/`, `tools/ids/` | Datos de satélites, señales de prueba de SSTV y base de ID de DMR |
| `tools/release/` | `paquete.py` arma el paquete de Pascal; `make_release.py` es el de OpenDMR |

---

## Compilar

1. Descarga el código; el vocoder y P25 son submódulos:

   ```powershell
   git clone --recursive -b complementos https://github.com/vargasmiguel/OpenDMR.git
   ```

   Pascal está en la rama `complementos`. Si lo clonaste sin `--recursive`: `git submodule update --init` en la carpeta principal.

2. Las herramientas, que no están en el repositorio: **GNU GCC 13.3.0 + binutils 2.42 + newlib 4.2.0 (csky-elfabiv2)**, compiladas del código de GNU por [tools/toolchain/build.sh](tools/toolchain/build.sh).

   - Windows: descarga `csky-gnu-win64.zip` de [Releases](https://github.com/va3bpf/OpenDMR/releases/tag/toolchain-gcc-13.3.0) y descomprímelo en la carpeta principal, de modo que quede `toolchain/csky-gnu-win64/bin`. make viene de MSYS2 (<https://www.msys2.org>): `pacman -S make`.
   - Linux o WSL (x86_64, glibc 2.34 o posterior): descarga `csky-gnu-linux-x86_64.tar.xz` de la misma página y ejecuta `tar xf csky-gnu-linux-x86_64.tar.xz -C ~ && mv ~/csky-gnu-linux-x86_64 ~/csky-gnu`. También se puede compilar con `tools/toolchain/build.sh`, en unos 45 minutos.

   Las dos dan el mismo firmware, byte por byte. `make` comprueba que el resultado sea para el CK803S y se detiene si no lo es, porque un firmware para otra CPU no arranca.

3. Pon las herramientas en el PATH y ejecuta `make` en `src/`:

   ```powershell
   $env:PATH = "$PWD\toolchain\csky-gnu-win64\bin;C:\msys64\usr\bin;$env:PATH"
   cd src; make
   ```

   Linux o WSL: `cd src && make CROSS=~/csky-gnu/bin/csky-elfabiv2-`.

El resultado es `src/build/opendmr.bin`. Después, los complementos: `make -C addons all`. Cada complemento funciona solo con el firmware con el que se compiló.

## Pruebas

Las pruebas de `tests/` compilan los programas con el gcc del computador y los ejecutan; no necesitan radio.

1. Una sola vez: `py -3 -m pip install pytest numpy`, y un gcc. En Windows, MSYS2 con `pacman -S mingw-w64-ucrt-x86_64-gcc`; en Ubuntu, `sudo apt install gcc python3-pytest python3-numpy`; en macOS, `xcode-select --install`.
2. En la carpeta principal: `py -3 -m pytest` (en Linux y macOS, `python3 -m pytest`). Con `-k sms` se ejecutan solo las que llevan "sms" en el nombre.

La prueba que no se puede ejecutar por falta de algo se omite, y el resumen final dice qué falta.

## Escribir el firmware (desarrollo)

Cambia `COM6` por el puerto de tu cable.

- Primera instalación, o un radio que no arranca: radio apagado, ejecuta el comando, enciende antes de 30 s sin tocar teclas y, al terminar, apaga. Los pasos completos están en la sección 3 de la [guía de instalación](docs/installation.es.md).

  ```powershell
  py -u tools\backup\dm32_dump.py COM6 program src\build\opendmr.bin --write --start 0xC000
  ```

- Con el firmware ya funcionando y el cable puesto: `py tools\debug\fw_update.py src\build\opendmr.bin --port COM6`. Escribe solo lo que cambió, en unos 35 s, y reinicia el radio.

## Ramas y versiones

- **`complementos`** es Pascal. Cada cambio lo compila [Actions](https://github.com/vargasmiguel/OpenDMR/actions/workflows/paquete.yml), que publica una [versión](https://github.com/vargasmiguel/OpenDMR/releases) nueva con firmware, complementos, CPS e idiomas; los commits con `[skip ci]` no publican.
- `develop` y `main` son las de OpenDMR. Para contribuir a OpenDMR, mira [CONTRIBUTING.es.md](CONTRIBUTING.es.md).

---

## Proyectos relacionados

| Proyecto | Para qué |
|---|---|
| [OpenGD77](https://www.opengd77.com/) | De donde viene este firmware (motor de DMR, hotspot, textos); su CPS escribe los canales |
| OpenDM32 (RA4FHE), [hilo del foro](http://infotex58.ru/forum/index.php?topic=1168.0) | OpenGD77 para el DM-32, la referencia de las funciones |
| [rogerclarkmelbourne/DM32](https://github.com/rogerclarkmelbourne/DM32) | Copia y escritura de la memoria del DM-32 |
| [M7OCM/DM-32UV](https://github.com/M7OCM/DM-32UV) | CPS y firmware originales, para volver a ellos |
| [infamy/DM32-Protocol-Spec](https://github.com/infamy/DM32-Protocol-Spec) | El protocolo de programación del DM-32 |
| [gzalo/RadioFoundry](https://github.com/gzalo/RadioFoundry) | Otro firmware abierto de DMR que admite el DM-32UV |

## Licencias

**El firmware completo no se puede usar comercialmente.** Manda el encabezado de cada archivo y el texto de [LICENSE](LICENSE) y [NOTICE](NOTICE), que está en inglés y no cambia. En resumen:

| Parte | Licencia |
|---|---|
| Archivos propios de OpenDMR (`Copyright (C) 2026 Junqiang Shi, VA3BPF / BG8AM`): casi todo `src/`, y `tools/` | Tipo BSD, cláusula 4: uso comercial solo con permiso escrito de Junqiang Shi (VA3BPF) |
| Código tomado de OpenGD77 y de OpenDM32 | Tipo BSD de OpenGD77, cláusula 4: sin uso comercial |
| `src/freertos/` | FreeRTOS, MIT |
| Código portado de [gzalo/RadioFoundry](https://github.com/gzalo/RadioFoundry) | MIT (texto completo en NOTICE) |
| `vocoder/`, `p25/`, `ysf/`, `dstar/`, `nxdn/` | De OpenDMR, con partes de mbelib y DSD (ISC). AMBE, AMBE+2 e IMBE son tecnología de DVSI, con patentes |
| Letras de `tools/fonts/ttf/` | SIL Open Font License 1.1 |

El detalle, archivo por archivo, está en la [tabla en inglés](README.en.md#licences).

## Apoyar a OpenDMR

Pascal existe gracias a OpenDMR, de VA3BPF. Estas donaciones son para su autor, no para esta versión.

<a href="https://ko-fi.com/opendmr"><img src="https://ko-fi.com/img/githubbutton_sm.svg" alt="Apoyar a OpenDMR en Ko-fi"></a>

- **Ko-fi** (tarjetas y otros): <https://ko-fi.com/opendmr>
- **PayPal**: <https://paypal.me/va3bpf>
- **WeChat**: [código](https://github.com/va3bpf/OpenDMR/blob/develop/docs/donate/wechat.jpg), en el repositorio de OpenDMR

## Agradecimientos

A RA4FHE (Alexey), autor de OpenDM32, que dijo en el foro que el código se puede distribuir y modificar libremente. A Roger Clark VK3KYY, Kai Ludwig DG4KLU y los demás autores de OpenGD77; a andynvkz (OpenUV008, herramientas de memoria) y a todos los del hilo del DM-32 en el foro.
