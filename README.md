# EC Opto 2A

Compresor óptico para macOS, desarrollado con C++ y JUCE. Inspirado en el comportamiento de los compresores ópticos clásicos con célula T4; no es una emulación certificada ni afiliada a Teletronix.

## Características
- Formatos Audio Unit (AU) y VST3.
- Controles Gain y Peak Reduction.
- Modos Compress y Limit.
- Detector con liberación de doble etapa y énfasis de agudos en el sidechain.
- Etapa armónica suave con oversampling 2x.
- Medidor analógico de reducción de ganancia.

## Compilar en macOS

Requisitos: Xcode Command Line Tools, CMake y conexión a internet para descargar JUCE 8.0.6.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
```

Los artefactos se generan dentro de `build/ECOpto2A_artefacts/Release/` (AU y VST3).

## Instalación manual
- AU: `~/Library/Audio/Plug-Ins/Components`
- VST3: `~/Library/Audio/Plug-Ins/VST3`

Copia el bundle correspondiente a la carpeta indicada y reinicia o vuelve a escanear los plugins en tu DAW.

## Nota
El proyecto todavía requiere validación auditiva y pruebas de compatibilidad en Logic Pro, GarageBand, REAPER u otros hosts antes de considerarse una versión de producción.
