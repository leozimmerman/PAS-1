# RmsCHOP

Un **CHOP de TouchDesigner** escrito en C++ que mide el RMS del audio que le entra con la librería **ya compilada** del
[01-PasRms](../01-PasRms). La librería se hizo con JUCE; este proyecto no usa JUCE: solo incluye el header público
(`pas/RmsMeter.h`) y linkea el archivo de la librería (`libPasRms.a` / `PasRms.lib`).

- **Entrada:** audio (un Audio Device In CHOP o un Audio File In CHOP).
- **Salida:** un número por canal (`rms1`, `rms2`...), el RMS de lo que sonó desde el cuadro anterior,
  para mover cualquier cosa en TouchDesigner.
- **Parámetro:** *Smoothing* (página *Custom*), el mismo suavizado que el slider del 02-RmsMeter (módulo 2).
- **Solo Mac y Windows:** TouchDesigner no existe para Linux.

| | Un plugin de JUCE | TouchDesigner (este CHOP) |
|---|---|---|
| Clase base | `juce::AudioProcessor` | `TD::CHOP_CPlusPlusBase` |
| Cómo se crea | `createPluginFilter()` | `CreateCHOPInstance()` (más `FillCHOPPluginInfo` y `DestroyCHOPInstance`) |
| Calcular | `processBlock`, una vez por bloque de audio | `execute`, una vez por cuadro de TouchDesigner (60 por segundo) |
| Las muestras | `buffer.getReadPointer (canal)` y `buffer.getNumSamples()` | `input->getChannelData (canal)` y `input->numSamples` |
| Parámetros | `AudioProcessorValueTreeState` | `setupParameters` y `getParDouble ("Smoothing")` |
| La librería | — | `meter.process (puntero, cantidad, canal)` |

Los **headers de TouchDesigner** (`CHOP_CPlusPlusBase.h`, `CPlusPlus_Common.h`) no están en el repo: vienen con TouchDesigner
y el `CMakeLists.txt` los toma de tu instalación, así coinciden con tu versión. Son de Derivative y tienen su propia licencia
(*Shared Use License*, en el encabezado de cada uno).

**Licencia de TouchDesigner:** desde la versión 2019.10000, los operadores C++ (CPlusPlus CHOP y Custom OPs) funcionan
también con la licencia **Non-Commercial** gratuita ([release notes](https://derivative.ca/UserGuide/Release_Notes/099/2019.10000/next)).

## Compilar

Hace falta TouchDesigner instalado, un compilador de C++ y CMake (Xcode en Mac, Visual Studio en Windows: lo de [REQUISITOS.md](../../../REQUISITOS.md)).
Son dos pasos, siempre en **Release**:

**1. Compilar la librería** `01-PasRms` en Release con Projucer (ver su [README](../01-PasRms/README.md#compilar-en-release)).
Tiene que quedar en `../01-PasRms/Builds/MacOSX/build/Release/libPasRms.a` (Mac)
o en `..\01-PasRms\Builds\VisualStudio2022\x64\Release\Static Library\PasRms.lib` (Windows).

**2. Compilar el CHOP**, desde esta carpeta:

```bash
# macOS
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build

# Windows
cmake -B build
cmake --build build --config Release
```

Si compilaste la librería con Visual Studio 2026, o la tenés en otro lugar, indicá el archivo:
`cmake -B build -DPAS_RMS_LIB="ruta/a/PasRms.lib"`.

**Por qué en Release y cómo enlaza** (lo resuelve el `CMakeLists.txt`):

- **Mac:** la librería lleva JUCE adentro, y JUCE usa partes de macOS (*frameworks*) que hay que nombrar al linkear:
  Cocoa, Foundation, IOKit, Security (los pide `juce_core`) y Accelerate (`juce_audio_basics`). Cada módulo de JUCE las lista en su header (`OSXFrameworks`).
- **Windows:** la librería y el CHOP tienen que estar compilados igual: **x64**, **Release** y el mismo *runtime* de C++
  (*MultiThreadedDLL*, `/MD`, el que usan Projucer y CMake por defecto). Si uno está en Debug y el otro en Release, no linkea.

El `CMakeLists.txt` busca los headers de TouchDesigner en:

| Sistema | Carpeta |
|---|---|
| macOS | `/Applications/TouchDesigner.app/Contents/Resources/tfs/Samples/CPlusPlus/CHOP` |
| Windows | `C:/Program Files/Derivative/TouchDesigner/Samples/CPlusPlus/CHOP` |

Si tu TouchDesigner está en otro lugar, en TouchDesigner *Help → Browse Samples* abre la carpeta `Samples`; pasale la subcarpeta `CPlusPlus/CHOP`:

```bash
cmake -B build -DTD_SDK_DIR="/ruta/a/Samples/CPlusPlus/CHOP"
```

| Sistema | Qué sale | Dónde |
|---|---|---|
| macOS | `RmsCHOP.plugin` (una carpeta, como los `.vst3`) | `build/RmsCHOP.plugin` |
| Windows | `RmsCHOP.dll` | `build\Release\RmsCHOP.dll` |

En Mac, si tu TouchDesigner es la versión para Intel y tu Mac tiene Apple Silicon (o al revés), el plugin tiene que coincidir con TouchDesigner:
`cmake -B build -DCMAKE_OSX_ARCHITECTURES=x86_64` (Intel) o `arm64` (Apple Silicon). La librería también tiene que incluir esa arquitectura
(`lipo -archs libPasRms.a` muestra cuáles tiene).

### Debug y Release
Para TouchDesigner conviene **Release** (los comandos de arriba): más rápido, y en Windows un `.dll` en Debug necesita las librerías de depuración de Visual Studio.
Para depurar con breakpoints hay que compilar **las dos cosas** en Debug (la librería y el CHOP, con `-DPAS_RMS_LIB` apuntando a la de Debug)
y "adjuntar" el debugger a TouchDesigner desde Xcode o Visual Studio.

## Usarlo en TouchDesigner

### Mientras lo desarrollás: CPlusPlus CHOP
1. Crear un **Audio Device In CHOP** (o un **Audio File In CHOP** con un archivo de [`audiofiles/`](../../../audiofiles)).
2. Crear un **CPlusPlus CHOP** y conectarle el audio a la entrada.
3. En el parámetro **Plugin** (página *Load*), elegir `build/RmsCHOP.plugin` (Mac) o `build\Release\RmsCHOP.dll` (Windows).
4. El CHOP muestra los canales `rms1` y `rms2`. En la página *Custom* está **Smoothing**.
5. Para usar el valor: por ejemplo, un **Circle TOP** con el parámetro *Radius* en modo expresión:
   ```
   0.1 + op('cplusplus1')['rms1'] * 2
   ```
   (`cplusplus1` es el nombre del CPlusPlus CHOP; si el círculo se mueve poco, subí el `* 2`, o pasá el valor por un **Math CHOP** con *Range*).

**Si lo recompilás** con TouchDesigner abierto, primero liberalo: en el CPlusPlus CHOP, **Unload Plugin** (página *Load*);
después de compilar, **Re-Init Class** para cargarlo de nuevo.

### Ya terminado: como operador propio (Custom OP)
Copiá el `.plugin` o el `.dll` a la carpeta *Plugins* de TouchDesigner y aparece en el menú de operadores (pestaña *Custom*) como **PAS RMS**,
sin necesitar un CPlusPlus CHOP:

| Sistema | Carpeta |
|---|---|
| Windows | `Documentos\Derivative\Plugins` (`C:\Users\<usuario>\Documents\Derivative\Plugins`) |
| macOS | `~/Library/Application Support/Derivative/TouchDesigner099/Plugins` |

También se puede poner una carpeta `Plugins` al lado del `.toe`. Más detalle en
[Custom Operators](https://docs.derivative.ca/Custom_Operators) y [CPlusPlus CHOP](https://docs.derivative.ca/CPlusPlus_CHOP), en la documentación de Derivative.
