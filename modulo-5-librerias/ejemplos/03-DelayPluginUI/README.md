# DelayPluginUI

El [03-DelayPlugin](../../../modulo-4-sampling-plugins/ejemplos/03-DelayPlugin) del módulo 4 con una **interfaz nueva**.
El procesador (DSP, parámetros, estado) es **exactamente el mismo**: `PluginProcessor.h` y `PluginProcessor.cpp` son copias.
Solo cambia el editor (`PluginEditor.h` y `.cpp`). Para ver qué cambió:

```bash
diff -r ../../../modulo-4-sampling-plugins/ejemplos/03-DelayPlugin/Source Source
```

- **Knobs** dibujados a mano, con un arco de valor en gradiente.
- **Visualización del eco:** la señal original (celeste) y las repeticiones (naranja), cada una *tiempo* después de la anterior y
  multiplicada por *feedback*. Muestra lo que haría el delay con un solo golpe, y se actualiza con los knobs y con la automatización del DAW.
- **Fuente propia** ([Space Mono](https://fonts.google.com/specimen/Space+Mono)) embebida en el plugin.
- **Ventana redimensionable** (esquina de abajo a la derecha) con la proporción fija: todo crece junto.

No hace falta entender el código línea por línea: la idea es conocer las herramientas que existen para hacer una interfaz.

## Herramientas

| Herramienta | Para qué | Dónde está en este ejemplo |
|---|---|---|
| **Paleta** | Todos los colores en un solo lugar: cambiar el aspecto es cambiar 8 líneas | `namespace Palette`, en `PluginEditor.h` |
| **`LookAndFeel`** | Cambia cómo se dibujan los componentes de JUCE (sliders, botones, labels) sin escribir componentes nuevos. Se hereda de `LookAndFeel_V4` y se reescriben solo las funciones que interesan | `DelayLookAndFeel::drawRotarySlider` y `getLabelFont` |
| **`Path`** y **gradientes** | Dibujar formas propias (arcos, curvas, polígonos) y rellenarlas o contornearlas con un color que cambia de un punto a otro (`ColourGradient`) | Los arcos del knob, la curva de los ecos |
| **BinaryData** | Meter archivos (fuentes, imágenes, SVG) **dentro** del plugin: no dependen de lo que tenga instalado cada computadora | La fuente: `BinaryData::SpaceMonoRegular_ttf` |
| **`Timer`** | Redibujar varias veces por segundo, para que el dibujo siga a los parámetros aunque los mueva la automatización del DAW | `EchoDisplay` (30 veces por segundo) |
| **`FlexBox`** (y `Grid`) | Repartir el espacio entre componentes sin calcular cada rectángulo a mano, como en CSS | Las tres columnas de knobs, en `resized` |
| **Redimensionar** | `setResizable`, `setResizeLimits` y `getConstrainer()->setFixedAspectRatio`: el host deja cambiar el tamaño y se mantiene la proporción | Constructor del editor |
| **SVG con `Drawable`** | Íconos y dibujos hechos en Inkscape, Illustrator o Figma: `Drawable::createFromImageData` con el SVG de BinaryData | No lo usamos: es el siguiente paso natural |

### Cómo se embebe un archivo (BinaryData)
- **CMake:** `juce_add_binary_data (DelayPluginUIData SOURCES Resources/SpaceMono-Regular.ttf ...)` y `DelayPluginUIData` en `target_link_libraries`.
- **Projucer:** agregar el archivo al proyecto y marcarlo como *Binary Resource* (en el `.jucer` de este ejemplo, el grupo *Resources*).
- En el código: `#include "BinaryData.h"` y `BinaryData::<nombre del archivo sin puntos ni guiones>` y `..._ttfSize`.

La fuente es de [Google Fonts](https://fonts.google.com/specimen/Space+Mono), con licencia **SIL Open Font License** ([`Resources/OFL.txt`](Resources/OFL.txt)):
se puede usar y redistribuir dentro de un programa, incluso comercial, siempre que la licencia viaje con la fuente.

### Lo que no usamos, pero existe
- **WebView:** la interfaz hecha con HTML, CSS y JavaScript dentro del plugin (`WebBrowserComponent`). Ejemplo: `JUCE/examples/Plugins/WebViewPluginDemo.h`.
- **OpenGL:** dibujar con la placa de video, para visualizaciones pesadas (`juce_opengl`).
- **[melatonin_inspector](https://github.com/sudara/melatonin_inspector):** un inspector de componentes, como el de los navegadores: ver el tamaño y la posición de cada componente mientras el plugin corre.
- **Diseñar antes de programar:** maquetar la interfaz en [Figma](https://www.figma.com/) (u otro) y exportar los colores, medidas y SVG.
- **Plugins open source con interfaces trabajadas**, para leer cómo lo hacen: [Surge XT](https://github.com/surge-synthesizer/surge) y [Vital](https://github.com/mtytel/vital) (los dos con JUCE).

**Códigos:** fabricante `Pas1`, plugin `Dlyu`. Validar el AU (Mac): `auval -v aufx Dlyu Pas1`.

## Compilar

Antes: tener instalado lo de [REQUISITOS.md](../../../REQUISITOS.md). JUCE se busca igual que en los demás ejemplos
(Projucer: *Global Path*; CMake: la carpeta `JUCE` al lado de `PAS-1`, o `-DJUCE_PATH`).

### Con Projucer
1. Abrir `DelayPluginUI.jucer`, elegir el exportador (Xcode, Visual Studio 2022, Visual Studio 2026 o Linux Makefile) y *Save and Open in IDE*.
2. Compilar:
   - **Xcode:** esquema *DelayPluginUI - All* y *Product → Build*. Para probarlo, esquema *DelayPluginUI - Standalone Plugin* y ▶.
   - **Visual Studio:** *Compilar → Compilar solución*. Para probarlo, clic derecho en *DelayPluginUI_StandalonePlugin → Establecer como proyecto de inicio* y F5.
   - **Linux:** `cd Builds/LinuxMakefile && make`.

| Exportador | Dónde queda cada formato (con *Debug*) |
|---|---|
| Xcode | `Builds/MacOSX/build/Debug/` → `DelayPluginUI.vst3`, `DelayPluginUI.component` (AU), `DelayPluginUI.app` |
| Visual Studio 2022 | `Builds\VisualStudio2022\x64\Debug\VST3\DelayPluginUI.vst3` y `...\x64\Debug\Standalone Plugin\DelayPluginUI.exe` |
| Visual Studio 2026 | igual, en `Builds\VisualStudio2026\` |
| Linux Makefile | `Builds/LinuxMakefile/build/DelayPluginUI.vst3` y `Builds/LinuxMakefile/build/DelayPluginUI` |

Con Xcode y Linux, *Enable Plugin Copy Step* viene activado: al compilar, el plugin **ya queda instalado**
(ver el [README del 02-GainPlugin](../../../modulo-4-sampling-plugins/ejemplos/02-GainPlugin/README.md#con-projucer)).

### Con CMake
Desde esta carpeta:

```bash
cmake -B build
cmake --build build
```

| Sistema | Dónde queda cada formato |
|---|---|
| macOS | `build/DelayPluginUI_artefacts/VST3/DelayPluginUI.vst3`, `.../AU/DelayPluginUI.component`, `.../Standalone/DelayPluginUI.app` |
| Windows | `build\DelayPluginUI_artefacts\Debug\VST3\DelayPluginUI.vst3` y `...\Debug\Standalone\DelayPluginUI.exe` |
| Linux | `build/DelayPluginUI_artefacts/VST3/DelayPluginUI.vst3` y `.../Standalone/DelayPluginUI` |

`COPY_PLUGIN_AFTER_BUILD` está en `FALSE`: hay que copiarlo a mano (ver *Instalar*).
En Linux hacen falta las [dependencias de JUCE](https://github.com/juce-framework/JUCE/blob/master/docs/Linux%20Dependencies.md).

### Debug y Release
Las tablas son para **Debug** (para desarrollar). Para tocar o compartir, compilá en **Release**: es mucho más rápido.
(en Xcode, *Product → Scheme → Edit Scheme... → Run → Build Configuration*; en Visual Studio, el desplegable *Debug / Release* de arriba;
en Linux Makefile, `make CONFIG=Release`; en CMake, `cmake --build build --config Release` en Windows o `cmake -B build -DCMAKE_BUILD_TYPE=Release` en Mac y Linux).
Si en Debug el audio se corta, probá en Release antes de pensar que el código está mal.

## Instalar

Como cualquier plugin del módulo 4: copiar el `.vst3` (y en Mac el `.component`) a la carpeta de plugins del sistema.
Los pasos completos están en el [README del 02-GainPlugin](../../../modulo-4-sampling-plugins/ejemplos/02-GainPlugin/README.md#instalar).

## Probarlo sin DAW

Con el **Standalone**: como es un efecto, usa la entrada de la placa (micrófono). Arranca con la entrada muda para no acoplar:
**con auriculares puestos**, en *Options → Audio/MIDI Settings...* desactivá *Mute audio input*.
También se puede cargar en el AudioPluginHost de JUCE (ver el [README del 02-GainPlugin](../../../modulo-4-sampling-plugins/ejemplos/02-GainPlugin/README.md#probarlo-sin-daw)).
