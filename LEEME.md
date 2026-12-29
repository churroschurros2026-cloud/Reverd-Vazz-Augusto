# Reverb VAZZ

## Estado
Motor DSP compilado y probado en Linux (44.1/48/96 kHz, 6 modos, 3 calidades).
El plugin JUCE (procesador, interfaz, presets) TODAVÍA NO se compiló ni se probó en un DAW.

## Obtener el .vst3 sin instalar nada (GitHub)
1. Crear un repositorio y subir el contenido de esta carpeta, incluida `.github` (oculta).
2. Pestaña Actions > Build VST3 > Run workflow.
3. Al terminar, descargar el artefacto `ReverbVAZZ-VST3-win64`.

## Compilar en tu PC (Windows 11)
Instalar Visual Studio 2022 ("Desarrollo para el escritorio con C++"), CMake y Git. En la carpeta:

    cmake -B build -A x64
    cmake --build build --config Release

Resultado: `build\ReverbVazz_artefacts\Release\VST3\Reverb VAZZ.vst3`

## Instalar y usar en REAPER
1. Copiar `Reverb VAZZ.vst3` a `C:\Program Files\Common Files\VST3\`.
2. REAPER > Options > Preferences > Plug-ins > VST > Re-scan.
3. En una pista, botón FX > buscar "Reverb VAZZ".
En un envío (bus auxiliar) usar MIX 100 %. Como inserto, 15-35 % (el preset inicial usa 70 %).

## Presets
Los 30 de fábrica están en la tabla `presets` de `Source/PresetManager.cpp`:
nombre, modo (0 Hall, 1 Church, 2 Room, 3 Spring, 4 Plate, 5 Ambient), mix, decay (s),
pre-delay (ms), high cut (Hz), low cut (Hz), damping, width, brightness.
Agregar una línea y recompilar. Los tuyos se guardan con Save (.vazz) en %APPDATA%\ReverbVazz.
Settings: restaurar preset y cambiar tamaño de ventana.

## Límites de esta versión
- La interfaz usa tu imagen como fondo, con los controles dibujados encima; se ve algo borrosa por encima de 100 %.
- El ecualizador decorativo de la imagen es estático. El visualizador muestra curva teórica y nivel de salida.
- El tamaño "Size" de la imagen no es un control (no había perilla).
- Sin MIDI ni sincronía de transporte: en una reverb no hacen falta aquí.
