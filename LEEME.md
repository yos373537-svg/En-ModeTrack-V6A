# ModeTrack V-6A (gratis, versión 0.1)
## Compilar en la nube (GitHub)
1. Crea un repositorio en github.com y sube el CONTENIDO de esta carpeta.
2. Comprueba que exista .github/workflows/build.yml (la carpeta empieza por punto y puede quedar oculta).
3. Pestaña Actions -> "Compilar plugin" -> Run workflow.
4. Al terminar en verde, descarga ModeTrack-Windows o ModeTrack-macOS.

## Instalar
Windows: copia "ModeTrack V-6A.vst3" a C:\Program Files\Common Files\VST3
macOS: VST3 en /Library/Audio/Plug-Ins/VST3 y AU en /Library/Audio/Plug-Ins/Components
(sin firma de Apple, macOS puede bloquearlo).

Pendiente: probar en DAW, AAX, instaladores, firma, sidechain externo,
limitador brickwall, oversampling configurable, medidor de entrada/salida.
Antes de publicarlo, revisa las condiciones de licencia de JUCE.
