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

## Plugins

Un plugin no se ejecuta solo: lo carga un **host** (un DAW, o el AudioPluginHost de JUCE). Lo compilamos en tres formatos:

- **VST3:** lo cargan casi todos los DAW, en Mac, Windows y Linux.
- **AU:** Logic y GarageBand. Solo Mac.
- **Standalone:** el plugin como app, con su propia ventana de configuración de audio. Sirve para probarlo sin DAW.

Para que el DAW lo encuentre, se copia a la carpeta de plugins del sistema:

| Sistema | VST3 | AU |
|---|---|---|
| macOS | `~/Library/Audio/Plug-Ins/VST3/` | `~/Library/Audio/Plug-Ins/Components/` |
| Windows | En el Explorador: **Disco local (C:) → Archivos de programa → Archivos comunes → VST3** (la ruta real es `C:\Program Files\Common Files\VST3\`). Pide permisos de administrador; si no existe, creala | — |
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
