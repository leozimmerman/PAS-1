# Módulo 4 · Sampling y plugins

Primero, tocar un archivo de audio con un teclado: sampling. Después, pasar de app a plugin para usar lo nuestro dentro de un DAW.

## Ejemplos

| Carpeta | Qué muestra |
|---|---|
| [`ejemplos/01-SimpleSampler`](ejemplos/01-SimpleSampler) | Sampler monofónico (app): el archivo entero en memoria, posición de lectura, transposición por velocidad de lectura, sample rate del archivo frente al de la placa, interpolación lineal, attack/release, disparo por MIDI |
| [`ejemplos/02-GainPlugin`](ejemplos/02-GainPlugin) | El plugin más simple: un efecto con un parámetro de gain. Las diferencias entre una app y un plugin, cómo compilarlo e instalarlo en Mac, Windows y Linux |
| [`ejemplos/03-DelayPlugin`](ejemplos/03-DelayPlugin) | El 05-DelayApp del módulo 2 como plugin de efecto: la entrada es la pista del DAW, parámetros automatizables, buffer circular reservado en `prepareToPlay`, cola |
| [`ejemplos/04-SynthPlugin`](ejemplos/04-SynthPlugin) | El 04-MidiTiming del módulo 3 como plugin de instrumento: solo bus de salida, el MIDI llega del host en `processBlock` (exacto a la muestra), teclado en pantalla |
| [`ejemplos/05-SamplerPlugin`](ejemplos/05-SamplerPlugin) | El 01-SimpleSampler como plugin de instrumento: el sample vive en el procesador, `getCallbackLock`, el estado guarda la ruta del archivo y lo recarga |

## Ejercicio

La consigna del sábado está en [`ejercicios/`](ejercicios): **TP 4**, un plugin propio. Parte 1: compilar, instalar y abrir un plugin
en un DAW, y crear uno en blanco desde Projucer. Parte 2: un efecto o instrumento propio, con parámetros automatizables y estado guardado.

## Compilar

Cada ejemplo tiene un `.jucer` y un `CMakeLists.txt`, igual que HelloJuce del módulo 1:

- **Projucer:** abrir el `.jucer`, elegir el exportador (Xcode, Visual Studio 2022, Visual Studio 2026 o Linux Makefile: el que coincida con tu versión de Visual Studio) y *Save and Open in IDE*.
- **CMake:** desde la carpeta del ejemplo, `cmake -B build` y `cmake --build build`.

Projucer toma JUCE de su *Global Path*; CMake lo busca en la carpeta `JUCE` al lado de `PAS-1`
(si copiás un ejemplo a otro lugar, usá `-DJUCE_PATH`). El README de cada ejemplo lo explica.

## Debug y Release

El mismo código se puede compilar de dos formas. **Debug** es para escribir y buscar errores; **Release**, para usar el programa o pasárselo a otra persona.

| | Debug | Release |
|---|---|---|
| Optimización | Ninguna: el compilador traduce el código tal cual | Alta: reordena, saca cuentas que sobran, usa instrucciones vectoriales |
| Velocidad | Lenta (el procesamiento de audio puede ir 5 a 10 veces más lento) | Rápida |
| Debugger | Breakpoints, paso a paso, ver el valor de las variables | Salta de forma rara; muchas variables aparecen como "optimizadas" |
| `jassert` | Activos: frenan el programa cuando algo está mal | No existen |
| `DBG (...)` | Imprime en la consola | No hace nada |
| Tamaño | Grande (el VST3 del 02 pesa unos 20 MB) | Mucho más chico |

Para audio, esto importa por tres cosas:

- **Clicks en Debug no siempre son un error.** Si el procesamiento es pesado, en Debug el bloque puede no llegar a tiempo y se escuchan cortes.
  Antes de concluir que el algoritmo es lento, probalo en Release.
- **Los `jassert` son avisos.** JUCE tiene muchos: un índice fuera de rango, una función llamada desde el hilo equivocado,
  un `juce::String` con tildes escrito como texto común. En Debug el programa se frena y te muestra la línea; en Release el error pasa de largo
  (a veces sin síntomas, a veces con un cuelgue).
- **En Windows, un programa en Debug no anda en otra computadora.** Usa las librerías de depuración de Visual Studio,
  que solo están instaladas donde hay Visual Studio. Lo que compartís (un plugin, una app) va en Release.

### Cómo elegir la configuración

| Herramienta | Cómo |
|---|---|
| Xcode | *Product → Scheme → Edit Scheme... → Run → Build Configuration* |
| Visual Studio | El desplegable *Debug / Release* de la barra de arriba |
| Linux Makefile (Projucer) | `make CONFIG=Release` |
| CMake con Xcode o Visual Studio | `cmake --build build --config Release` |
| CMake con Makefiles o Ninja (Mac y Linux por defecto) | `cmake -B build -DCMAKE_BUILD_TYPE=Release` y después `cmake --build build` |

El resultado queda en una carpeta `Debug` o `Release` (por ejemplo `Builds/MacOSX/build/Release/`); el README de cada ejemplo dice dónde.

**Regla práctica:** mientras escribís y probás, Debug. Para medir rendimiento, tocar en vivo o compartir, Release.

## Plugins

Un plugin no se ejecuta solo: lo carga un **host** (un DAW, o el AudioPluginHost de JUCE). Lo compilamos en tres formatos:

- **VST3:** lo cargan casi todos los DAW, en Mac, Windows y Linux.
- **AU:** Logic y GarageBand. Solo Mac.
- **Standalone:** el plugin como app, con su propia ventana de configuración de audio. Sirve para probarlo sin DAW.

Para que el DAW lo encuentre, se copia a la carpeta de plugins del sistema:

| Sistema | VST3 | AU |
|---|---|---|
| macOS | `~/Library/Audio/Plug-Ins/VST3/` | `~/Library/Audio/Plug-Ins/Components/` |
| Windows | `C:\Program Files\Common Files\VST3\` (pide permisos de administrador) | — |
| Linux | `~/.vst3/` | — |

**La copia puede ser automática.** En Projucer, la opción *Enable Plugin Copy Step* (en *Exporters → tu exportador → Debug / Release*)
hace que el IDE copie el plugin a esa carpeta **cada vez que compilás**. Viene activada en Xcode y en Linux, así que ahí el plugin
queda instalado solo; en Visual Studio viene desactivada, porque la carpeta de Windows pide permisos de administrador.
En CMake, lo mismo se activa con `COPY_PLUGIN_AFTER_BUILD TRUE` en el `CMakeLists.txt` (en los ejemplos está en `FALSE`).
Si un plugin "se actualizó solo" o "aparece aunque no lo copié", es por esto.

Cada plugin se identifica con dos códigos de 4 caracteres, el del fabricante y el del plugin. Si armás tu propio plugin a partir de un ejemplo,
**cambiá los dos códigos y el nombre**: dos plugins con los mismos códigos se confunden.

Los pasos completos (dónde queda cada archivo al compilar, la copia automática, que el DAW lo reescanee, firma y Gatekeeper en Mac,
validar el AU, probarlo sin DAW) están en el [README del 02-GainPlugin](ejemplos/02-GainPlugin/README.md).

Más detalle sobre Projucer y CMake en el [README de HelloJuce](../modulo-1-entorno/ejemplo/HelloJuce/README.md).
