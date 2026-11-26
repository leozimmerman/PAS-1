# SynthPlugin

El [04-MidiTiming](../../../modulo-3-sintesis/ejemplos/04-MidiTiming) del módulo 3 convertido en **plugin de instrumento**:
seno monofónico con ADSR, y cada mensaje MIDI atendido en su muestra exacta (el bloque partido en tramos). El DSP es el mismo.

| | 04-MidiTiming | SynthPlugin |
|---|---|---|
| Tipo | App | Instrumento: *Plugin is a Synth* + *Plugin MIDI Input* (en CMake, `IS_SYNTH` y `NEEDS_MIDI_INPUT`). VST3 *Instrument/Synth*, AU `aumu` |
| Buses | `setAudioChannels (0, 2)` | Solo un bus de salida: un instrumento no tiene entrada de audio |
| MIDI de hardware | `deviceManager` + `MidiMessageCollector` | Lo manda el host, en el `MidiBuffer` de `processBlock`, con la posición de cada mensaje en el bloque |
| Teclado en pantalla | `MidiKeyboardState` en `MainComponent` | El estado vive en el procesador y el editor lo dibuja; se suma al MIDI del host con `processNextMidiBuffer` |
| Parámetros | Sliders que escriben `std::atomic` | Volumen y ADSR como parámetros del host |

La estructura (procesador, editor, attachments, estado) es la del [02-GainPlugin](../02-GainPlugin): ver sus comentarios.

**Códigos:** fabricante `Pas1`, plugin `Synt`.

## Compilar

Antes: tener instalado lo de [REQUISITOS.md](../../../REQUISITOS.md). JUCE se busca igual que en los demás ejemplos
(Projucer: *Global Path*; CMake: la carpeta `JUCE` al lado de `PAS-1`, o `-DJUCE_PATH`).

### Con Projucer
1. Abrir `SynthPlugin.jucer`, elegir el exportador (Xcode, Visual Studio 2022, Visual Studio 2026 o Linux Makefile) y *Save and Open in IDE*.
2. Compilar:
   - **Xcode:** esquema *SynthPlugin - All* y *Product → Build*. Para probarlo, esquema *SynthPlugin - Standalone Plugin* y ▶.
   - **Visual Studio:** *Compilar → Compilar solución*. Para probarlo, clic derecho en *SynthPlugin_StandalonePlugin → Establecer como proyecto de inicio* y F5.
   - **Linux:** `cd Builds/LinuxMakefile && make`.

| Exportador | Dónde queda cada formato (con *Debug*) |
|---|---|
| Xcode | `Builds/MacOSX/build/Debug/` → `SynthPlugin.vst3`, `SynthPlugin.component` (AU), `SynthPlugin.app` |
| Visual Studio 2022 | `Builds\VisualStudio2022\x64\Debug\VST3\SynthPlugin.vst3` y `...\x64\Debug\Standalone Plugin\SynthPlugin.exe` |
| Visual Studio 2026 | igual, en `Builds\VisualStudio2026\` |
| Linux Makefile | `Builds/LinuxMakefile/build/SynthPlugin.vst3` y `Builds/LinuxMakefile/build/SynthPlugin` |

Con Xcode y Linux, *Enable Plugin Copy Step* viene activado: al compilar, el plugin **ya queda instalado**
(ver [Plugins](../../README.md#plugins) y el [README del 02](../02-GainPlugin/README.md#con-projucer)).

### Con CMake
Desde esta carpeta:

```bash
cmake -B build
cmake --build build
```

| Sistema | Dónde queda cada formato |
|---|---|
| macOS | `build/SynthPlugin_artefacts/VST3/SynthPlugin.vst3`, `.../AU/SynthPlugin.component`, `.../Standalone/SynthPlugin.app` |
| Windows | `build\SynthPlugin_artefacts\Debug\VST3\SynthPlugin.vst3` y `...\Debug\Standalone\SynthPlugin.exe` |
| Linux | `build/SynthPlugin_artefacts/VST3/SynthPlugin.vst3` y `.../Standalone/SynthPlugin` |

`COPY_PLUGIN_AFTER_BUILD` está en `FALSE`: hay que copiarlo a mano (ver *Instalar*).
En Linux hacen falta las [dependencias de JUCE](https://github.com/juce-framework/JUCE/blob/master/docs/Linux%20Dependencies.md).

### Debug y Release
Las tablas son para **Debug** (para desarrollar). Para tocar o compartir, compilá en **Release**: es mucho más rápido.
(en Xcode, *Product → Scheme → Edit Scheme... → Run → Build Configuration*; en Visual Studio, el desplegable *Debug / Release* de arriba;
en Linux Makefile, `make CONFIG=Release`; en CMake, `cmake --build build --config Release` en Windows o `cmake -B build -DCMAKE_BUILD_TYPE=Release` en Mac y Linux).
Si en Debug el audio se corta, probá en Release antes de pensar que el código está mal.

## Instalar

Copiar el `.vst3` (y en Mac el `.component`) a la carpeta de plugins del sistema: la tabla está en
[Plugins](../../README.md#plugins), en el README del módulo. Que el DAW lo encuentre, firma, cuarentena y caché de AU:
[README del 02-GainPlugin](../02-GainPlugin/README.md#instalar).

Validar el AU (Mac), con el `.component` ya copiado:

```bash
auval -v aumu Synt Pas1      # aumu = instrumento
```

## Probarlo sin DAW

Con el **Standalone**: tocá el teclado de la ventana con el mouse. Para un teclado MIDI de hardware, activalo en
*Options → Audio/MIDI Settings...* (en el plugin lo lee el host, no nuestro código).
También se puede cargar en el AudioPluginHost de JUCE (ver el [README del 02](../02-GainPlugin/README.md#probarlo-sin-daw)).
