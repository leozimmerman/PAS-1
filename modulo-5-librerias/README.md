# Módulo 5 · Librerías

Sacar el código de audio de un proyecto para usarlo en otros: una librería hecha con JUCE que se usa desde TouchDesigner;
el mismo algoritmo en otros frameworks de audio; y una interfaz más trabajada para un plugin.

## Ejemplos

| Carpeta | Qué muestra |
|---|---|
| [`ejemplos/01-PasRms`](ejemplos/01-PasRms) | El RMS del 02-RmsMeter (módulo 2) como librería estática hecha con JUCE (plantilla *Static Library* de Projucer): header público sin JUCE, implementación con JUCE, compilar en Release, una prueba desde un programa sin JUCE |
| [`ejemplos/02-RmsCHOP`](ejemplos/02-RmsCHOP) | Un CHOP de TouchDesigner (C++) que enlaza la librería ya compilada: una librería hecha con JUCE usada desde un entorno que no es JUCE |
| [`ejemplos/03-DelayPluginUI`](ejemplos/03-DelayPluginUI) | El 03-DelayPlugin (módulo 4) con una interfaz nueva: `LookAndFeel`, `Path` y gradientes, fuente embebida con BinaryData, animación, `FlexBox`, ventana redimensionable |

El 02 usa la carpeta `01-PasRms` por ruta relativa (y la librería compilada adentro): tienen que estar juntas.

## Otros frameworks

El mismo algoritmo, escrito para otros frameworks de audio (miniaudio, PortAudio, Pure Data, Max, VCV Rack, Daisy, Bela...):
en [`otros-frameworks.md`](otros-frameworks.md). Cambia el "envoltorio" (cómo llegan las muestras); el algoritmo es el mismo.

## Compilar

- **01-PasRms:** con Projucer (`PasRms.jucer`) en **Release**; también tiene un `CMakeLists.txt` con una prueba.
- **02-RmsCHOP:** solo CMake, después de compilar la librería. Necesita TouchDesigner instalado (Mac o Windows).
- **03-DelayPluginUI:** un plugin, como los del módulo 4, con `.jucer` y `CMakeLists.txt`:
  - **Projucer:** abrir el `.jucer`, elegir el exportador (Xcode, Visual Studio 2022, Visual Studio 2026 o Linux Makefile) y *Save and Open in IDE*.
  - **CMake:** desde la carpeta del ejemplo, `cmake -B build` y `cmake --build build`.

Projucer toma JUCE de su *Global Path*; CMake lo busca en la carpeta `JUCE` al lado de `PAS-1` (o con `-DJUCE_PATH`).
Cómo instalar un plugin y probarlo: [README del 02-GainPlugin](../modulo-4-sampling-plugins/ejemplos/02-GainPlugin/README.md) del módulo 4.
El README de cada ejemplo tiene los detalles.
