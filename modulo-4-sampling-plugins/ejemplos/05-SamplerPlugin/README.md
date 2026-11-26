# SamplerPlugin

El [01-SimpleSampler](../01-SimpleSampler) convertido en **plugin de instrumento**: el mismo sampler monofónico
(archivo en memoria, transposición, sample rate, interpolación lineal, attack/release), ahora dentro de un DAW.

| | 01-SimpleSampler | SamplerPlugin |
|---|---|---|
| Dónde vive el sample | En `MainComponent` | En el **procesador**. El botón y el `FileChooser` están en el editor, pero el editor se destruye al cerrar la ventana: el sample no puede vivir ahí |
| Cambiar el sample sin romper el audio | Candado del `deviceManager` (`getAudioCallbackLock`) | Candado del procesador (`getCallbackLock`): el host lo toma en cada `processBlock`. Es lo mismo |
| MIDI | `deviceManager` + `MidiMessageCollector` | Lo manda el host en `processBlock` (como en el 04-SynthPlugin); los mensajes se atienden al principio del bloque, igual que en el 01 |
| Forma de onda y posición | `paint` y `Timer` en `MainComponent` | En el editor, leyendo el buffer y un `std::atomic` del procesador |
| Parámetros | Sliders y un botón que escriben `std::atomic` | Volumen, nota raíz (`AudioParameterInt`), interpolación (`AudioParameterBool`, con `ButtonAttachment`), attack y release |
| Estado | — | Se guarda la **ruta** del archivo y se vuelve a cargar al abrir el proyecto |

**Si el archivo se movió**, se renombró o abrís el proyecto en otra computadora, el plugin no lo encuentra y queda sin sample
(arriba dice *No se encontro el sample*). Se guarda la ruta y no el audio para que el proyecto no pese lo mismo que el archivo.

La estructura (procesador, editor, attachments, estado) es la del [02-GainPlugin](../02-GainPlugin): ver sus comentarios.

**Códigos:** fabricante `Pas1`, plugin `Smpl`.

## Compilar

Antes: tener instalado lo de [REQUISITOS.md](../../../REQUISITOS.md). JUCE se busca igual que en los demás ejemplos
(Projucer: *Global Path*; CMake: la carpeta `JUCE` al lado de `PAS-1`, o `-DJUCE_PATH`).

### Con Projucer
1. Abrir `SamplerPlugin.jucer`, elegir el exportador (Xcode, Visual Studio 2022, Visual Studio 2026 o Linux Makefile) y *Save and Open in IDE*.
2. Compilar:
   - **Xcode:** esquema *SamplerPlugin - All* y *Product → Build*. Para probarlo, esquema *SamplerPlugin - Standalone Plugin* y ▶.
   - **Visual Studio:** *Compilar → Compilar solución*. Para probarlo, clic derecho en *SamplerPlugin_StandalonePlugin → Establecer como proyecto de inicio* y F5.
   - **Linux:** `cd Builds/LinuxMakefile && make`.

| Exportador | Dónde queda cada formato (con *Debug*) |
|---|---|
| Xcode | `Builds/MacOSX/build/Debug/` → `SamplerPlugin.vst3`, `SamplerPlugin.component` (AU), `SamplerPlugin.app` |
| Visual Studio 2022 | `Builds\VisualStudio2022\x64\Debug\VST3\SamplerPlugin.vst3` y `...\x64\Debug\Standalone Plugin\SamplerPlugin.exe` |
| Visual Studio 2026 | igual, en `Builds\VisualStudio2026\` |
| Linux Makefile | `Builds/LinuxMakefile/build/SamplerPlugin.vst3` y `Builds/LinuxMakefile/build/SamplerPlugin` |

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
| macOS | `build/SamplerPlugin_artefacts/VST3/SamplerPlugin.vst3`, `.../AU/SamplerPlugin.component`, `.../Standalone/SamplerPlugin.app` |
| Windows | `build\SamplerPlugin_artefacts\Debug\VST3\SamplerPlugin.vst3` y `...\Debug\Standalone\SamplerPlugin.exe` |
| Linux | `build/SamplerPlugin_artefacts/VST3/SamplerPlugin.vst3` y `.../Standalone/SamplerPlugin` |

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
auval -v aumu Smpl Pas1      # aumu = instrumento
```

## Probarlo sin DAW

Con el **Standalone**: *Cargar sample...* (hay algunos en [`audiofiles/`](../../../audiofiles)) y tocá el teclado de la ventana.
El teclado MIDI de hardware se activa en *Options → Audio/MIDI Settings...*. El Standalone también guarda el estado al cerrar su ventana:
al volver a abrirlo, recarga el último sample (sirve para probar `setStateInformation` sin DAW).
También se puede cargar en el AudioPluginHost de JUCE (ver el [README del 02](../02-GainPlugin/README.md#probarlo-sin-daw)).
