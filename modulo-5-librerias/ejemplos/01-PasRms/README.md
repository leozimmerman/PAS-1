# PasRms

El medidor de RMS del [02-RmsMeter](../../../modulo-2-buffer/ejemplos/02-RmsMeter) (módulo 2) convertido en una **librería estática hecha con JUCE**,
creada con la plantilla de Projucer *Static Library*. La usa un CHOP de TouchDesigner ([02-RmsCHOP](../02-RmsCHOP)), que no es un proyecto JUCE:
**una librería hecha con JUCE se compila una vez y se usa desde un entorno que no es JUCE.**

- **Usa JUCE adentro:** el RMS lo calcula `juce::AudioBuffer::getRMSLevel` (la misma cuenta del 02-RmsMeter: cuadrados, promedio, raíz),
  y también usa `juce::jlimit` y `juce::isPositiveAndBelow`. El **suavizado** sigue escrito a mano (`ultimo * n + nuevo * (1 - n)`), ahora por canal.
- **Pero el header no tiene JUCE:** `include/pas/RmsMeter.h` solo usa C++ estándar. Quien usa la librería no necesita JUCE ni su `JuceHeader.h`:
  solo el header y el archivo de la librería.
- **Recibe `const float*` y una cantidad:** un puntero a la primera muestra y cuántas hay. Es lo que tienen en común JUCE,
  TouchDesigner y casi todos los frameworks de audio (ver [otros frameworks](../../otros-frameworks.md)).

```
01-PasRms/
├── PasRms.jucer             el proyecto de Projucer (plantilla Static Library)
├── include/pas/RmsMeter.h   el header público: QUÉ hace. Sin JUCE
├── src/RmsMeter.cpp         la implementación: CÓMO lo hace. Con JUCE
├── test/main.cpp            una prueba: un programa sin JUCE que usa la librería
└── CMakeLists.txt           lo mismo con CMake (y la prueba)
```

```cpp
#include "pas/RmsMeter.h"

pas::RmsMeter meter;
meter.prepare (2);                                       // 2 canales (pide memoria: antes de empezar)
meter.setSmoothing (0.8f);
float rms = meter.process (samples, numSamples, canal);  // en cada bloque (no pide memoria)
```

## Qué es una librería estática

Un programa es código compilado que se puede ejecutar. Una **librería** es código compilado que **no** se ejecuta solo: lo usan otros programas.
Una librería **estática** es un archivo (`.a` en Mac y Linux, `.lib` en Windows) que, al compilar el programa que la usa,
se copia **dentro** de ese programa (eso es *linkear*). El programa final ya no necesita el archivo de la librería.

Para usarla hacen falta dos cosas:

1. **El header** (`include/pas/RmsMeter.h`), para que el compilador sepa qué funciones hay: su carpeta va en las *rutas de búsqueda de headers*.
2. **El archivo de la librería** (`libPasRms.a` / `PasRms.lib`), con el código ya compilado: se le pasa al *linker*.

El `namespace pas` es un "apellido" para los nombres: `pas::RmsMeter` no choca con otra `RmsMeter` de otra librería.

**Por qué el header no tiene JUCE:** si `RmsMeter.h` incluyera JUCE, cada proyecto que lo usa tendría que tener JUCE configurado
(sus rutas, sus `#define`). Dejando JUCE solo en el `.cpp`, ese trabajo se hace una vez, al compilar la librería.

**Lleva JUCE adentro:** los módulos de JUCE se compilan dentro de la librería. Por eso un proyecto JUCE no debería usar esta librería ya compilada
(tendría JUCE dos veces): en un proyecto JUCE conviene agregar `src/RmsMeter.cpp` al proyecto. Y como lleva JUCE, quien la distribuye
tiene que respetar la licencia de JUCE (AGPLv3, o una licencia comercial de JUCE).

## Cómo se creó

En Projucer: *File → New Project... → Library → Static Library*. La plantilla no crea archivos y trae los módulos de una app de consola
(`juce_core`, `juce_data_structures`, `juce_events`). Dejamos solo los que usa la librería: agregamos `juce_audio_basics` (para `AudioBuffer`),
que necesita `juce_core`, y sacamos `juce_data_structures` y `juce_events`. Después, los archivos de `include/` y `src/`.
En *Project Settings → Header Search Paths* está `../../include` (relativo a la carpeta del exportador, `Builds/<exportador>/`),
para que `src/RmsMeter.cpp` encuentre `"pas/RmsMeter.h"`.

## Compilar (en Release)

Compilala en **Release**: es la versión que se usa desde otro programa (más rápida y, en Windows, compatible con el CHOP en Release).

### Con Projucer
1. Abrir `PasRms.jucer`, elegir el exportador y *Save and Open in IDE*.
2. Elegir **Release** y compilar:
   - **Xcode:** *Product → Scheme → Edit Scheme... → Run → Build Configuration → Release*, y *Product → Build*.
   - **Visual Studio:** *Release* y *x64* en la barra de arriba, y *Compilar → Compilar solución*.
   - **Linux:** `cd Builds/LinuxMakefile && make CONFIG=Release`.

| Exportador | Dónde queda la librería |
|---|---|
| Xcode | `Builds/MacOSX/build/Release/libPasRms.a` |
| Visual Studio 2022 | `Builds\VisualStudio2022\x64\Release\Static Library\PasRms.lib` |
| Visual Studio 2026 | `Builds\VisualStudio2026\x64\Release\Static Library\PasRms.lib` |
| Linux Makefile | `Builds/LinuxMakefile/build/libPasRms.a` |

Con *Debug* es lo mismo, cambiando `Release` por `Debug`.

### Con CMake (y la prueba)
El `CMakeLists.txt` arma la misma librería (con el `add_library` de CMake y los módulos de JUCE) y un programa de prueba
que mide un seno de amplitud 1 y comprueba que da 0.7071 (1 / √2). Desde esta carpeta:

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release      # en Windows: cmake -B build
cmake --build build --config Release
```

| Sistema | La prueba | La librería |
|---|---|---|
| macOS y Linux | `./build/pas_rms_test` | `build/libPasRms.a` |
| Windows | `build\Release\pas_rms_test.exe` | `build\Release\PasRms.lib` |

Tiene que mostrar `RMS medido: 0.7071`, los valores con suavizado acercándose de a poco y `OK`.
CMake busca JUCE en la carpeta `JUCE` al lado de `PAS-1` (o con `-DJUCE_PATH=/ruta/a/JUCE`).
