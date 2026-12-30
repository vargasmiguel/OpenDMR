# Contribuir a OpenDMR

[English](CONTRIBUTING.md) (texto completo)

Estas son las reglas de OpenDMR en resumen; si algo difiere, vale el texto en inglés. Este firmware funciona en radios que la gente usa al aire, así que todo cambio de código se compila y se prueba en un radio antes de revisarse.

1. **Lo que más ayuda es un buen reporte.** Para un error: modelo del radio, versión (Info firmware), qué hiciste, qué esperabas y qué pasó. Para una función nueva: qué quieres hacer en el radio. Las funciones nuevas se acuerdan antes de escribir el código.
2. **Solo pull requests probados.** Di en la descripción cómo lo probaste. En OpenDMR van a la rama `develop`.
3. **Compila con las herramientas del repositorio** (ver [Compilar](README.md#compilar)): todo `src/`, con `make clean && make`, sin avisos nuevos y con `CPU: ck803s, multilib ck803` al final.
4. **Prueba en un radio**: usa la función como la usaría cualquiera, revisa lo que está cerca (otros modos, scan, dual watch) y, si algo se guarda, apaga y enciende para ver que sigue ahí.
5. **Un cambio por pull request**, sin mezclar formato ni textos de otras partes.
6. **Cuida lo que ya hay**: el [estilo del código](docs/coding-style.md); los textos de pantalla en `tools/text/languages/en.json` y después `py tools\text\gen_text.py`; los datos guardados por versiones anteriores deben seguir sirviendo; los dos manuales, `docs/manual.en.md` y `docs/manual.es.md`.
7. **Licencia**: lo que aportes queda bajo la licencia del repositorio ([LICENSE](LICENSE), [NOTICE](NOTICE)), con su condición de uso no comercial. No agregues código del firmware original, de códecs de fabricantes ni de proyectos con licencias incompatibles, y di de dónde viene lo que portes.
