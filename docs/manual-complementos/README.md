# Pascal

<img src="../pascal/portada.png" alt="Pascal, un boston terrier, junto a un Baofeng DM-32UV">

Manual del firmware con complementos para el Baofeng DM-32: instala por cable solo las funciones que usas y quítalas cuando quieras.

**Español** · [English](README.en.md) · [Descargar en PDF](OpenDMR-Complementos-manual.pdf)

<table><tr>
<td><img src="img/boot.png" width="240" alt="La pantalla de inicio"></td>
<td><img src="img/addons1.png" width="240" alt="Complementos"></td>
<td><img src="img/sat-pass.png" width="240" alt="El pase de un satélite"></td>
</tr></table>

Versión paquete-12 · 30 de diciembre de 2026 · de HJ6MVV<br>github.com/vargasmiguel/OpenDMR, rama complementos<br>Basado en OpenDMR, de VA3BPF, y en la versión Peperina, de Pablo, LU8HPA (Pablog5395 en GitHub). Uso no comercial.

## La idea

El DM-32 tiene memoria de sobra para guardar programas, pero muy poca para tenerlos todos funcionando a la vez. Los complementos aprovechan esa diferencia.

Un complemento es una función que no va dentro del firmware. Se guarda en la memoria de datos del radio, aparece en el menú con su propio icono y ocupa RAM solo mientras está abierta. Al salir, deja la RAM libre para la siguiente.

Así cada quien arma su radio: quien trabaja satélites instala Satélites y SSTV; quien no juega, no carga juegos. No hay que compilar nada ni elegir entre varias versiones del firmware.

| Siempre en el firmware | Complementos |
|---|---|
| FM, DMR, P25, NXDN, M17, YSF con WIRES-X y D-STAR<br>Mensajes (SMS)<br>APRS: recibir, enviar y mensajes<br>Scan, dual watch, GPS y radio FM<br>Los temas, incluidos Pascal Noche y Pascal Día | Satélites, SSTV, ACARS y TETRA<br>Espectro con cascada<br>Hotspot por cable<br>Copiar frecuencia<br>Página y código QR de estaciones APRS<br>Tetris, Snake y Pac-Man |

Pascal es la versión de OpenDMR con complementos de HJ6MVV, y se llama así por su perro. Para verlo al encender el radio, activa **Pant. inicio** en Opciones → Opc. radio; si cargaste una imagen propia desde el CPS, aparece la tuya. La versión exacta está en Acerca de → Info firmware.

## Contenido

1. [Copia de seguridad](#1-copia-de-seguridad)
2. [Instalar los complementos](#2-instalar-los-complementos)
3. [Quitar y actualizar](#3-quitar-y-actualizar)
4. [Abrirlos en el radio](#4-abrirlos-en-el-radio)
5. [Satélites](#5-satélites)
6. [SSTV](#6-sstv)
7. [Espectro](#7-espectro)
8. [ACARS y Copiar frecuencia](#8-acars-y-copiar-frecuencia)
9. [APRS QR y Hotspot](#9-aprs-qr-y-hotspot)
10. [TETRA y los juegos](#10-tetra-y-los-juegos)
11. [Mensajes y temas](#11-mensajes-y-temas)
12. [Límites y qué está probado](#12-límites-y-qué-está-probado)
13. [Para desarrolladores: cómo funciona](#13-para-desarrolladores-cómo-funciona)
14. [Para desarrolladores: haz el tuyo](#14-para-desarrolladores-haz-el-tuyo)

## 1. Copia de seguridad

Hazla antes de instalar nada. La memoria de datos guarda la calibración de fábrica de tu radio, y la de otro radio no sirve.

Necesitas el cable de programación, la batería cargada, **Chrome o Edge** (Safari no sirve), internet y `opendmr-cps.html`, que viene en `OpenDMR-Complementos.zip`. El CPS descarga lo demás.

1. Conecta el cable, enciende el radio y abre `opendmr-cps.html`. En la pantalla de inicio, pulsa **Abrir** en el DM-32.
2. Pulsa **Conectar** y elige el puerto del cable. Arriba debe decir «Conectado».
3. Entra a **Flasher**, en el grupo Firmware de la izquierda, y espera a que diga «Última versión publicada». Después abre **Copias y restaurar**.
4. En **Flash de programa** pulsa **Copiar**. Apaga y enciende el radio antes de 30 segundos, como lo pide el CPS. Tarda cerca de un minuto.
5. Haz lo mismo con **Flash de datos**. Tarda unos 10 minutos.
6. Guarda en un lugar seguro los archivos `dm32-program-FECHA.bin` y `dm32-data-FECHA.bin`, que quedan en Descargas.

<img src="img/cps-inicio.png" width="760" alt="La pantalla de inicio de Pascal CPS. Para volver a ella, pulsa Pascal arriba a la izquierda.">

*La pantalla de inicio de Pascal CPS. Para volver a ella, pulsa Pascal arriba a la izquierda.*

<img src="img/cps-copias.png" width="760" alt="Copias y restaurar. «Copiar» lee el radio; «Escribir…» hace lo contrario y le devuelve una copia.">

*Copias y restaurar. «Copiar» lee el radio; «Escribir…» hace lo contrario y le devuelve una copia.*

El CPS compara cada copia con el radio y avisa si no coincide. Para volver al firmware que tenías, escribe esas copias desde esta misma página.

> [!NOTE]
> **¿Tu radio todavía tiene el firmware original de Baofeng?**
>
> Después de la copia, usa **Instalar en una radio original** en el mismo Flasher. Cuando arranque Pascal, sigue con los complementos.

## 2. Instalar los complementos

1. Con el radio conectado, entra a **Complementos**.
2. El CPS descarga la última versión publicada. Espera a que lo diga.
3. Marca los que quieres. La barra muestra cuánto ocupan de los 256 KB; los once caben juntos.
4. Pulsa **Instalar firmware y complementos**. Si el radio ya tiene ese firmware, el botón dice **Aplicar a la radio**.
5. Confirma con **Instalar ahora**. El radio se reinicia solo a mitad del proceso.
6. Espera el mensaje **Listo. Instalados: …**

> [!WARNING]
> **No desconectes el cable ni apagues el radio** hasta que aparezca «Listo».

<img src="img/cps-aviso.png" width="760" alt="La confirmación. «Hacer la copia primero» te lleva a la copia de seguridad.">

*La confirmación. «Hacer la copia primero» te lleva a la copia de seguridad.*

<img src="img/cps-elegir.png" width="760" alt="La página Complementos, con seis marcados.">

*La página Complementos, con seis marcados.*

### Sin internet junto al radio

Descarga antes `OpenDMR-Complementos.zip`, descomprímelo y pulsa **Elegir carpeta…** para elegir la carpeta completa. No sirven el zip ni archivos sueltos: el firmware, los complementos y los programas que los instalan van juntos.

### Menús en español

El firmware trae los menús en inglés; el español se agrega una vez. En **Idiomas**, el español ya aparece marcado: usa el botón **Escribir en la radio** de esa página, no el de la barra superior.

Después, en el radio: **Options → Language → Español**.

<img src="img/cps-idiomas.png" width="760" alt="La página Idiomas del CPS">

## 3. Quitar y actualizar

### Quitar un complemento

En la página **Complementos**, desmárcalo y pulsa **Aplicar a la radio**. No pide confirmación: al terminar dice «Listo. Quitados: …». Para tenerlo otra vez, márcalo y aplica.

<img src="img/cps-quitar.png" width="760" alt="Al desmarcar SSTV, junto al botón aparece «Quitar: 1».">

*Al desmarcar SSTV, junto al botón aparece «Quitar: 1».*

<table><tr>
<td><img src="img/notice.png" width="240" alt="El aviso del radio cuando falta un complemento."></td>
</tr><tr>
<td>El aviso del radio cuando falta un complemento.</td>
</tr></table>

### Actualizar

Entra a **Complementos** y pulsa el botón: el CPS ya descargó la última versión, y pone el firmware y los complementos juntos. Si usas una carpeta, no mezcles archivos de dos paquetes.

- **Los juegos** siguen sirviendo después de cambiar el firmware.
- **Los demás** van con un firmware exacto. Si lo cambias por otro medio, el radio no los abre y avisa «Vuelva a instalarlo».

### Si algo no sale bien

| Qué ves | Qué hacer |
|---|---|
| No aparece el puerto del cable | Revisa que sea Chrome o Edge y que ningún otro programa esté usando el cable. Desconéctalo y conéctalo de nuevo. |
| «No se pudo descargar la última versión publicada» | Revisa internet y pulsa **Intentar otra vez**, o usa una carpeta descargada. |
| «La radio no volvió con el firmware nuevo» | Apaga el radio, enciéndelo y pulsa el botón otra vez. |
| «No cabe: sobran …» | Desmarca algún complemento. |
| «Hay otros datos en el espacio de los complementos» | Usa **Guardar copia y seguir**: guarda lo que había antes de escribir encima. |
| «Complemento no instalado» en el radio | Esa función necesita uno que falta. Instálalo. |
| «Vuelva a instalarlo» en el radio | Es de otro firmware. Instala los dos desde el CPS. |

## 4. Abrirlos en el radio

Están en **Menú → Herramientas → Complementos**, cada uno con su icono, igual que el menú principal.

<table><tr>
<td><img src="img/main.png" width="240" alt="1. Herramientas, en el menú principal."></td>
<td><img src="img/tools.png" width="240" alt="2. Complementos."></td>
<td><img src="img/addons1.png" width="240" alt="3. Los instalados."></td>
</tr><tr>
<td>1. Herramientas, en el menú principal.</td>
<td>2. Complementos.</td>
<td>3. Los instalados.</td>
</tr></table>

- Las **flechas** mueven la selección y la **tecla de menú** abre.
- Los números **1 a 9** abren directo el icono de esa posición.
- Con más de nueve hay otra página: sigue bajando o avanzando.
- La **tecla de retorno** sale y libera la memoria.

### Tres se usan desde otro lugar

| Complemento | Cómo empieza |
|---|---|
| TETRA | Al poner un canal o un VFO en modo TETRA. |
| Hotspot | Cuando MMDVMHost o BlueDV hablan por el cable. |
| APRS QR | Desde la página de una estación APRS, o desde el GPS para tu propia posición. |

### Qué pasa con la recepción

Con la mayoría, los receptores del radio siguen trabajando. **SSTV y TETRA** usan la misma memoria que los modos digitales: mientras están abiertos no se recibe DMR, YSF ni los demás. Al salir, todo vuelve a lo normal.

> [!NOTE]
> **Sobre las imágenes del radio en este manual**
>
> Están generadas en un computador con el mismo código que dibuja la pantalla del radio. Los indicativos, mensajes, pases y frecuencias son ejemplos inventados.

## 5. Satélites

Los próximos pases sobre tu ubicación, y las frecuencias corregidas por Doppler mientras el satélite pasa.

### Antes de usarlo

- El radio necesita la **hora** y tu **ubicación**, del GPS o escritas en la información del radio.
- Carga los datos de órbita (keps) desde la página **Satélites** del CPS. Envejecen: conviene renovarlos cada una o dos semanas.

### La lista

- Muestra los pases en orden, con su altura máxima y su duración.
- Solo salen los que pasan de cierta elevación, 20° si no lo cambias. **#** quita y pone ese filtro.
- La **tecla de menú** abre el pase.

### El pase

- El círculo es el cielo: la línea continua es lo que ya recorrió y la punteada lo que falta.
- El radio queda sintonizado y corrige el Doppler solo. El **PTT** transmite en la frecuencia de subida de ese momento.
- La **tecla de menú** cambia entre voz, APRS y otra frecuencia.
- **▼** cambia el círculo por un medidor de señal grande.
- **▲** abre SSTV, si el satélite es de FM y lo tienes instalado.
- **\*** muestra los demás pases de ese satélite.

> [!NOTE]
> **En la frecuencia de APRS** el PTT envía una baliza, no voz. Hace falta una configuración APRS con el nombre del satélite, creada en el CPS.

<table><tr>
<td><img src="img/sat-list.png" width="240" alt="La lista. Arriba, el pase en curso."></td>
<td><img src="img/sat-pass.png" width="240" alt="El pase: posición, Doppler, tono y squelch."></td>
</tr><tr>
<td>La lista. Arriba, el pase en curso.</td>
<td>El pase: posición, Doppler, tono y squelch.</td>
</tr></table>

## 6. SSTV

Recibe y envía imágenes por el canal que tengas en pantalla, que debe ser de FM.

<table><tr>
<td><img src="img/sstv-wait.png" width="200" alt="Esperando. Atenuada, la última recibida."></td>
<td><img src="img/sstv-rx.png" width="200" alt="Recibiendo, línea por línea."></td>
<td><img src="img/sstv-send.png" width="200" alt="Lista para enviar con el PTT."></td>
<td><img src="img/sstv-sending.png" width="200" alt="Enviando: lo que va y lo que falta."></td>
</tr><tr>
<td>Esperando. Atenuada, la última recibida.</td>
<td>Recibiendo, línea por línea.</td>
<td>Lista para enviar con el PTT.</td>
<td>Enviando: lo que va y lo que falta.</td>
</tr></table>

### Recibir

- Deja la página abierta. Reconoce sola 14 modos: Robot, PD, Martin y Scottie.
- Las flechas pasan entre las imágenes guardadas y la perilla las amplía.
- Caben unas 14 en Robot 36 o 2 en PD120. Al llenarse, la nueva reemplaza la más vieja.
- Se conservan al apagar el radio.

### Enviar

- El **PTT** abre la página de envío y **otra vez el PTT** transmite. Retorno o PTT detienen el envío.
- Puedes reenviar la imagen recibida que estás viendo.
- Robot 36 tarda 36 segundos y PD120 unos 2 minutos: el límite de transmisión (TOT) del canal debe ser mayor.

### La tecla de menú

**Ver imagen**, **Enviar la recibida**, **Enviar la del CPS**, **Recepción** (la enciende o apaga), **Aviso al recibir** y **Borrar imagen**.

### Tus imágenes, desde el CPS

La página **SSTV** del CPS pasa las imágenes por el cable de programación:

- **Para enviar:** «Abrir imagen», elige el modo y pulsa «Escribir en la radio», el botón de esa misma página. En el radio aparece como «la del CPS».
- **Para guardar las recibidas:** «Leer las recibidas», luego «Leer» o «Leer todas», y «Guardar PNG».
- Si la imagen para enviar va a ocupar el lugar de alguna recibida, el CPS avisa antes de escribir.
- PD290 se puede recibir, pero no cargar desde el CPS: es tan grande que borraría los complementos.

## 7. Espectro

Muestra las señales que hay alrededor de una frecuencia. Arriba va la gráfica del nivel y abajo la cascada, una fila por pasada. **No transmite.**

- La **perilla** mueve el centro. Con los **números** escribes una frecuencia.
- **◀ ▶** cambian el ancho, de 275 kHz a 2,75 MHz.
- **▲ ▼** mueven el umbral, de 4 a 100 dB sobre el ruido. Sostenidas, de a 5.
- **#** cambia entre **Escucha auto** y **Solo marcar**.
- **\*** salta esa frecuencia hasta apagar el radio. Sostenida, para siempre.
- **PTT** abre **Solo escucha** en la señal encontrada. Otra vez PTT vuelve al barrido.
- **0** hace una pausa y la **tecla de menú** abre las opciones.

<table><tr>
<td><img src="img/spectrum.png" width="240" alt="Escuchando una señal."></td>
<td><img src="img/spectrum-only.png" width="240" alt="Solo escucha."></td>
</tr><tr>
<td>Escuchando una señal.</td>
<td>Solo escucha.</td>
</tr></table>

### Cómo escucha

- En **Escucha auto** termina la pasada, elige la señal más fuerte que pase el umbral, comprueba su frecuencia y abre el audio.
- Para ver todo el espectro sin que abra, sube el umbral al máximo. Al bajarlo hasta la punta de una señal, abre esa.
- El radio tiene un solo receptor: mientras barre no hay audio. El audio tarda de 1 a 4 segundos en abrir.

> [!NOTE]
> **Con otro radio muy cerca**
>
> Un transmisor a pocos metros satura el receptor. Puede verse por un momento una franja naranja a un lado, o salir una frecuencia vecina. Con un poco más de distancia mejora.

## 8. ACARS y Copiar frecuencia

### ACARS

Muestra los mensajes de texto que intercambian los aviones con tierra, en banda aérea. Solo recibe, y solo mientras la página está abierta.

- **◀ ▶** o la **perilla** recorren las frecuencias habituales. Empieza por 131.550, la mundial. Con los números escribes otra.
- **▲ ▼** eligen un mensaje y la **tecla de menú** lo abre.
- **SK2 + tecla de menú** los borra todos, con confirmación.

Abajo ves cuántos llegaron bien y cuántos dañados. Los dañados no se muestran.

<table><tr>
<td><img src="img/acars.png" width="240" alt="Los mensajes, el más nuevo arriba."></td>
<td><img src="img/acars-read.png" width="240" alt="Uno abierto."></td>
</tr><tr>
<td>Los mensajes, el más nuevo arriba.</td>
<td>Uno abierto.</td>
</tr></table>

### Copiar frecuencia

Encuentra la frecuencia y el tono de un radio que transmite cerca y los guarda en un canal nuevo.

1. Ábrelo: empieza a buscar de inmediato.
2. Transmite con el otro radio, a poca distancia.
3. Cuando diga **Encontrada**, la tecla de menú guarda el canal.

- **#** cambia entre VHF (137 a 180 MHz) y UHF (400 a 520 MHz).
- **\*** busca otra vez.
- Detecta tonos CTCSS y DCS. En DCS puede mostrar también el código inverso equivalente, como información.

<table><tr>
<td><img src="img/fc-scan.png" width="240" alt="Buscando."></td>
<td><img src="img/fc-found.png" width="240" alt="Frecuencia y tono encontrados."></td>
</tr><tr>
<td>Buscando.</td>
<td>Frecuencia y tono encontrados.</td>
</tr></table>

## 9. APRS QR y Hotspot

### APRS QR

Abre una estación APRS desde **Últ. escuchado**. Verás hacia dónde está, a qué distancia, cuándo se oyó, su posición y su comentario.

- La **tecla de menú** convierte la posición en un código QR para leer con el teléfono.
- **▲ ▼** o la perilla cambian el mapa: Android, Apple Maps, Google Maps, Amap y OpenStreetMap.
- Si la estación anuncia una frecuencia, el mismo menú ofrece pasar a ella (QSY).
- Para compartir **tu** posición, abre **GPS** con señal y avanza con **▶** hasta el código.

La brújula y la distancia aparecen cuando el radio conoce tu ubicación.

<table><tr>
<td><img src="img/aprs-station.png" width="240" alt="La estación."></td>
<td><img src="img/aprs-qr.png" width="240" alt="Su posición en QR."></td>
</tr><tr>
<td>La estación.</td>
<td>Su posición en QR.</td>
</tr></table>

### Hotspot

El radio hace de módem para MMDVMHost (Pi-Star) o BlueDV, con el cable de programación.

1. En **Opciones → Opc. generales → Modo Hotspot** elige MMDVM o BlueDV.
2. Conecta el cable y arranca el programa en el computador, con ese puerto a 115200 baudios.
3. El radio abre la pantalla solo.

- La frecuencia, el código de color y la potencia los pone el programa.
- Trabaja en DMR simplex. Con MMDVM también en YSF, si es el único modo activo.
- Termina cuando MMDVMHost calla 20 segundos; con BlueDV, con la tecla de retorno.

<table><tr>
<td><img src="img/hotspot-rx.png" width="240" alt="Una llamada que llega por radio."></td>
<td><img src="img/hotspot-tx.png" width="240" alt="Una llamada de la red, transmitida."></td>
</tr><tr>
<td>Una llamada que llega por radio.</td>
<td>Una llamada de la red, transmitida.</td>
</tr></table>

## 10. TETRA y los juegos

### TETRA

Recibe la señal de una estación base TETRA o el modo directo entre radios. **No transmite.**

- Pon la frecuencia en un canal o VFO y elige el modo TETRA (en el VFO, **SK1 + \*** pasa por los modos).
- Muestra la red, y en una llamada quién habla, el grupo y el intervalo.
- La voz viene apagada. Se enciende con **Voz TETRA** en la edición del canal y se apaga sola con el radio.
- **ENC** indica una llamada cifrada. No se descifra.

> [!WARNING]
> **Revisa la ley de tu país**
>
> En muchos lugares está prohibido escuchar redes que no son para el público, y a veces también recibir su señalización.

<table><tr>
<td><img src="img/tetra-call.png" width="240" alt="Una llamada de ejemplo."></td>
</tr><tr>
<td>Una llamada de ejemplo.</td>
</tr></table>

### Tetris, Snake y Pac-Man

<table><tr>
<td><img src="img/tetris.png" width="240" alt="Tetris. ◀ ▶ mueven, ▼ baja, ▲ gira y 5 la suelta."></td>
<td><img src="img/snake.png" width="240" alt="Snake. Las flechas dirigen. No toques el borde ni tu cuerpo."></td>
<td><img src="img/pacman.png" width="240" alt="Pac-Man. Las flechas dirigen; elige el giro antes de la esquina."></td>
</tr><tr>
<td><b>Tetris.</b> ◀ ▶ mueven, ▼ baja, ▲ gira y 5 la suelta.</td>
<td><b>Snake.</b> Las flechas dirigen. No toques el borde ni tu cuerpo.</td>
<td><b>Pac-Man.</b> Las flechas dirigen; elige el giro antes de la esquina.</td>
</tr></table>

También se juega con 2, 4, 6 y 8 como flechas. Mientras juegas, el **PTT no transmite**. La tecla de retorno sale. El mejor puntaje se conserva hasta apagar el radio o abrir otro juego.

## 11. Mensajes y temas

### Mensajes, siempre en el firmware

Los SMS están en el **menú principal** y no hay que instalarlos. Si tenías el complemento de SMS de la primera versión, el CPS lo retira al actualizar.

- Envía y recibe texto en DMR y M17, y mensajes APRS en un canal FM con APRS.
- **Textos rápidos** son frases ya escritas que se preparan en el CPS.

<table><tr>
<td><img src="img/sms-menu.png" width="240" alt="El menú, con un mensaje sin leer."></td>
<td><img src="img/sms-inbox.png" width="240" alt="La bandeja de entrada."></td>
</tr><tr>
<td>El menú, con un mensaje sin leer.</td>
<td>La bandeja de entrada.</td>
</tr></table>

### Pascal Noche y Pascal Día

**Pascal Noche**, verde militar con detalles naranjas, es el tema con el que arranca un radio donde no se ha elegido otro. **Pascal Día** es el mismo en claro. Se cambian en **Opciones → Opc. pantalla → Tema**.

Reemplazan a Peperina: si lo tenías elegido, el radio pasa a Pascal Noche. Tus temas personalizados no cambian.

**Auto** usa de día tu primer tema claro y de noche tu primer tema oscuro. Si no creaste uno de ese tipo, usa Pascal Día y Pascal Noche.

**Ocultar un tema:**

1. En el CPS pulsa **Leer de la radio**. Sin este paso podrías escribir una configuración vacía.
2. Entra a **Temas**, elige el tema y marca **Ocultar en el menú de temas de la radio**.
3. Pulsa **Escribir en la radio**, en la barra superior.

<table><tr>
<td><img src="img/main.png" width="240" alt="Pascal Noche."></td>
<td><img src="img/main-dia.png" width="240" alt="Pascal Día."></td>
</tr><tr>
<td>Pascal Noche.</td>
<td>Pascal Día.</td>
</tr></table>

<img src="img/cps-temas.png" width="760" alt="La página Temas del CPS también crea temas propios, hasta ocho.">

*La página Temas del CPS también crea temas propios, hasta ocho.*

## 12. Límites y qué está probado

### Límites

- Hay **256 KB** para complementos en la memoria de datos. Los once actuales caben juntos.
- Se abre **uno a la vez**. Si el CPS, el hotspot o un aviso a pantalla completa se ponen encima, el complemento se cierra y al volver empieza de nuevo.
- Un complemento tiene acceso a todo el radio. La comprobación detecta archivos dañados o de otro radio, no malintencionados: **instala solo los de confianza**.
- Por ahora solo hay complementos para el DM-32.

| Complemento | Memoria de datos | RAM abierto | ¿Sigue recibiendo modos digitales? |
|---|---|---|---|
| Satélites | 12,8 KB | 17,6 KB | Sí; en un pase, el radio queda en el satélite |
| SSTV | 20,4 KB | 55,4 KB | No |
| TETRA | 30,1 KB | 59,0 KB | No |
| ACARS | 10,3 KB | 17,9 KB | El radio queda en banda aérea |
| Espectro | 15,4 KB | 15,7 KB | El radio queda barriendo |
| Copiar frecuencia | 3,7 KB | 3,8 KB | El radio queda buscando |
| APRS QR | 6,6 KB | 7,8 KB | Sí |
| Hotspot | 13,0 KB | 18,8 KB | El radio queda como hotspot |
| Tetris, Snake, Pac-Man | 4 a 6 KB cada uno | 4 a 6 KB | Sí |

### Qué está probado

| Prueba | Resultado |
|---|---|
| En un radio real | Las dos primeras versiones se instalaron y funcionaron en un DM-32 prestado. No hubo una prueba función por función. |
| Esta versión | **Espectro** se usó en un DM-32 real, con otro radio muy cerca, hasta la versión 0.8; la 1.0 solo quita una línea de diagnóstico. Lo demás no se ha revisado función por función en un radio. |
| En computador | El cargador, la instalación con cortes y falta de espacio, los archivos equivocados y Tetris con teclas al azar pasan las pruebas automáticas. |
| CPS con un radio simulado | Instalar en un radio con el firmware original, actualizar desde los paquetes 2 y 9, quitar un complemento, copiar y restaurar las dos memorias, rechazar la copia de otro radio, y leer y escribir canales. El radio simulado imita el cable y las memorias, pero no ejecuta el firmware. |
| Pendiente de comprobar | Que cada complemento funcione completo al aire: un pase de satélite, enviar y recibir SSTV, el hotspot con un servidor, ACARS y TETRA. |

Dos pruebas automáticas quedan abiertas: la del código QR, que falla desde antes de este trabajo, y la de recepción TETRA, sin una biblioteca que necesita.

## 13. Para desarrolladores: cómo funciona

El firmware conserva el menú, la instalación y una tabla de funciones. El complemento pone lo demás.

### El recorrido de un complemento

1. El CPS escribe el archivo `.mod` en el almacén: 256 KB desde `0x4BF000` de la memoria de datos. Cada uno empieza en un sector de 4 KB.
2. El menú recorre los sectores, lee las cabeceras y muestra el nombre y el icono.
3. Al abrir, comprueba radio, versión, tamaño y CRC, y copia el código a la RAM.
4. Llama a `addon_main()` con la tabla de funciones y recibe `enter`, `leave`, `handle` y `draw`.
5. Al salir, la RAM queda libre.

### Dos clases

|  | Independientes | Enlazados |
|---|---|---|
| Cuáles | Los juegos | Los otros siete |
| Qué usan | Solo `addon_api.h` | Funciones internas del firmware |
| Al actualizar | Siguen sirviendo | Se reinstalan con cada compilación |
| Dónde están | `addons/` | `src/modules/` |

### Dos zonas de RAM

- **20 KB desde 0x3F400**, solo para complementos: los receptores siguen trabajando.
- **74,8 KB desde 0x44400**, prestados por los receptores digitales: la usan SSTV y TETRA.

### Dónde mirar en el código

| Archivo | Qué hace |
|---|---|
| `addons/sdk/addon_api.h` | El formato y la tabla de funciones |
| `src/services/addon.c` | Buscar, comprobar y cargar |
| `src/app/addon_screen.c` | El menú y la pantalla que los ejecuta |
| `src/modules/` | Los siete enlazados con el firmware |
| `tools/addons/addon_tool.py` | Listar, instalar, quitar y copiar desde la consola |
| `docs/addons.md` | La referencia completa |

Firmware: [github.com/vargasmiguel/OpenDMR](https://github.com/vargasmiguel/OpenDMR/tree/complementos), rama `complementos`.<br>CPS: [github.com/vargasmiguel/opendmr-cps](https://github.com/vargasmiguel/opendmr-cps/tree/complementos), rama `complementos`.

## 14. Para desarrolladores: haz el tuyo

Este complemento cuenta las teclas que pulsas. Es una carpeta con dos archivos; el nombre de la carpeta es su identificador.

**addons/hola/addon.mk**

```make
NAME    := Hola
VERSION := 1.0
```

<table><tr>
<td><img src="img/hola.png" width="240" alt="El complemento de ejemplo abierto"></td>
</tr></table>

**addons/hola/hola.c**

```c
#include "addon_api.h"

static const addon_api_t *api;
static int veces;

static void enter(void) { veces = 0; }

static bool handle(const addon_event_t *ev)
{
    if (ev->type != ADDON_EVENT_KEY_PRESS) return false;
    if (ev->key == ADDON_KEY_BACK) api->close();
    else veces++;
    return true; // dibujar otra vez
}

static void draw(void)
{
    char linea[32];
    int centro = api->width / 2;

    api->fill(0, 0, api->width, api->height, api->colour(0x001912), ADDON_ALPHA_OPAQUE);
    api->draw_status_bar();
    api->format(linea, sizeof(linea), "Teclas: %d", veces);
    api->draw_text(centro, 130, "Hola, radio", ADDON_FONT_20, ADDON_ALIGN_CENTER,
                   api->colour(0xFFFFFF));
    api->draw_text(centro, 160, linea, ADDON_FONT_17, ADDON_ALIGN_CENTER,
                   api->colour(0x5DEBDF));
    api->draw_keys(NULL, api->text("TEXT_UI_BACK", "Back"));
}

static const addon_app_t app = {.enter = enter, .handle = handle, .draw = draw};

const addon_app_t *addon_main(const addon_api_t *firmware)
{
    api = firmware;
    return &app;
}
```

### Compilar e instalar

```sh
make -C addons
python tools/addons/addon_tool.py PUERTO \
  install addons/build/dm32/hola.mod
```

También sirve **Elegir archivos .mod…** en la página Complementos del CPS.

### Reglas

- No llames a nada del firmware fuera de la tabla.
- `draw` solo dibuja: se llama varias veces por imagen.
- La tecla de retorno debe llamar a `close()`.
- Hasta 20 KB de RAM. No recibe el PTT.

**Icono:** un PNG con transparencia y `tools/addons/mkicon.py icono.png addons/hola/icon.c`. Sin él sale uno común. **Otra radio:** hacen falta su compilador y su zona de RAM en `addons/targets/`, y la misma tabla en su firmware. El código se comparte; el `.mod` se compila para cada radio.
