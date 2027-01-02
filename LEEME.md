# Pascal, firmware para el Baofeng DM-32

<img src="https://raw.githubusercontent.com/vargasmiguel/OpenDMR/complementos/docs/pascal/pascal-240-color.png" alt="Pascal, el perro que le da nombre a esta versión" width="140" align="right">

*In English: `README.md`, in this same folder.*

Pascal es la versión de OpenDMR con complementos de HJ6MVV. Se llama así por su perro.

Es un firmware para el DM-32 al que se le agregan o quitan funciones por cable, sin volver a compilarlo. Cada función aparte es un **complemento**: se guarda en la memoria de datos del radio y solo ocupa RAM mientras está abierta.

> Las dos primeras versiones se instalaron y funcionaron en un radio real, sin probar función por función. Las siguientes, incluida la primera con el nombre Pascal, todavía no. Haz la copia de seguridad (paso 4) antes de instalar nada.

**[Manual con imágenes](https://github.com/vargasmiguel/OpenDMR/blob/complementos/docs/manual-complementos/README.md)**: instalar, usar cada complemento, temas y cómo hacer uno propio. También [en PDF](https://github.com/vargasmiguel/OpenDMR/blob/complementos/docs/manual-complementos/OpenDMR-Complementos-manual.pdf).

## Descargar

**[Descargar OpenDMR-Complementos.zip](https://github.com/vargasmiguel/OpenDMR/releases/latest/download/OpenDMR-Complementos.zip)**: siempre es la última versión. La compila GitHub Actions con el código de este repositorio.

## Qué trae la carpeta

| Archivo | Qué es |
|---|---|
| `LEEME.md`, `README.md` | Esta guía, en español y en inglés |
| `opendmr-cps.html` | Pascal CPS: el programa con el que se instala todo y se programan los canales. Se abre en Chrome o Edge |
| `opendmr.bin` | El firmware |
| `opendmr_data.bin` | Los datos del firmware (voces digitales y letras con tilde). Va siempre junto con `opendmr.bin` |
| `addons/` | Los complementos, un archivo `.mod` cada uno |
| `idiomas/` | El español para los menús del radio, y el inglés de referencia |
| `tools/` | Dos programas pequeños que el CPS usa para actualizar y para hacer copias. No se abren a mano |
| `licencias/` | Las licencias de OpenDMR y de lo que usa |
| `VERSION.txt` | Qué versión es |

El CPS descarga solo la última versión publicada, así que con internet basta con abrir `opendmr-cps.html`. El resto de la carpeta sirve para instalar sin internet.

No cambies los archivos de lugar ni mezcles los de dos descargas: los complementos solo funcionan con el firmware que viene en su misma carpeta.

## Instalar

1. Carga la batería. Conecta el radio al computador con el cable y enciéndelo.
2. Abre `opendmr-cps.html` con **Chrome o Edge**. Safari no sirve.
3. En la pantalla de inicio, pulsa **Abrir** en el DM-32. Después pulsa **Conectar** y elige el puerto del cable.
4. **Copia de seguridad.** Entra al **Flasher**, tarea **Copias y restaurar**. Espera a que diga **Última versión publicada** (sin internet, pulsa **Elegir carpeta…** y elige esta) y copia las dos memorias: la flash de programa (1 minuto) y la flash de datos (unos 10 minutos). El CPS te pide apagar y encender el radio, y comprueba cada copia contra el radio. Guarda los dos archivos: tienen la calibración, y los de otro radio no sirven.
5. ¿El radio tiene todavía el firmware original de Baofeng? En el mismo **Flasher** usa **Instalar en una radio original**. Si ya tiene Pascal u OpenDMR, sáltate este paso.
6. Entra a **Complementos**. Marca los que quieras; caben todos. Pulsa el botón de instalar: actualiza el firmware si hace falta y pone los complementos. No desconectes el cable ni apagues el radio hasta que diga **Listo**.
7. Para los menús en español, entra a **Idiomas**, donde el español ya aparece marcado, y pulsa **Escribir en la radio**. Después, en el radio: Options → Language.

Para quitar un complemento, desmárcalo en la misma página y aplica el cambio.

## Los complementos

En el radio están en **Herramientas → Complementos**, cada uno con su icono, igual que el menú principal. Las flechas mueven, la tecla de menú abre y los números 1 a 9 abren directo.

| Complemento | Para qué sirve | Archivo |
|---|---|---|
| Satélites | Ver los próximos pases y trabajar satélites | `satellites.mod` |
| SSTV | Recibir y enviar imágenes por FM | `sstv.mod` |
| TETRA | Escuchar TETRA. Se usa al poner un canal o VFO en ese modo | `tetra.mod` |
| Espectro | Ver las señales de una banda en gráfica y cascada, y escucharlas. Solo recibe | `spectrum.mod` |
| ACARS | Recibir mensajes de datos de aviones | `acars.mod` |
| Copiar frecuencia | Captar la frecuencia de un radio cercano | `freqcopy.mod` |
| APRS con QR | Mostrar una estación recibida, o la tuya, como código QR | `aprsqr.mod` |
| Hotspot | Usar el radio como hotspot por cable, con MMDVM o BlueDV | `hotspot.mod` |
| Tetris, Snake, Pac-Man | Juegos | `tetris.mod`, `snake.mod`, `pacman.mod` |

Con SSTV o TETRA abiertos, el radio no recibe DMR ni los demás modos digitales. Los mensajes (SMS), WIRES-X, el resto de APRS y las voces digitales están siempre en el firmware.

## Temas

**Pascal Noche**, verde militar con detalles naranjas, es el tema con el que arranca un radio donde no se ha elegido ninguno. **Pascal Día** es el mismo en claro. Reemplazan a Peperina: un radio que lo tenía elegido pasa a Pascal Noche, y tus temas personalizados quedan como estaban. Los temas se cambian en Opciones → Opc. pantalla → Tema, y se ocultan, cambian de color o crean en la página **Temas** del CPS. En **Auto**, el radio usa de día tu primer tema claro y de noche tu primer tema oscuro; si no creaste ninguno de ese tipo, usa Pascal Día y Pascal Noche.

## La pantalla de inicio

Con **Pant. inicio** activada en Opciones → Opc. radio, al encender aparece Pascal, con los indicativos HJ6MVV, VA3BPF y LU8HPA. Si cargaste una imagen propia desde el CPS, aparece la tuya. La versión exacta está en **Acerca de → Info firmware**.

## Dónde está cada cosa en GitHub

| Qué | Dónde |
|---|---|
| Firmware y complementos | [vargasmiguel/OpenDMR](https://github.com/vargasmiguel/OpenDMR/tree/complementos), rama `complementos` |
| CPS | [vargasmiguel/opendmr-cps](https://github.com/vargasmiguel/opendmr-cps/tree/complementos), rama `complementos` |
| Descargas | [Releases](https://github.com/vargasmiguel/OpenDMR/releases) |
| Compilaciones | [Actions](https://github.com/vargasmiguel/OpenDMR/actions/workflows/paquete.yml): cada cambio en `complementos` compila y publica una versión nueva |
| Cómo funcionan los complementos y cómo hacer uno | [docs/addons.md](https://github.com/vargasmiguel/OpenDMR/blob/complementos/docs/addons.md) |
| Manual de los complementos | [docs/manual-complementos](https://github.com/vargasmiguel/OpenDMR/blob/complementos/docs/manual-complementos/README.md) |
| Manual del firmware | [docs/manual.es.md](https://github.com/vargasmiguel/OpenDMR/blob/complementos/docs/manual.es.md) |

Basado en [OpenDMR](https://github.com/va3bpf/OpenDMR), de VA3BPF, y en su versión Peperina, de Pablo, LU8HPA (Pablog5395 en GitHub). Uso no comercial: ver `licencias/`.
