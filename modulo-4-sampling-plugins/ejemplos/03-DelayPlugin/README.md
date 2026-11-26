# DelayPlugin

El [05-DelayApp](../../../modulo-2-buffer/ejemplos/05-DelayApp) del módulo 2 convertido en **plugin de efecto**:
delay estéreo con buffer circular, tiempo, feedback y dry/wet. El algoritmo es el mismo, línea por línea.

| | 05-DelayApp | DelayPlugin |
|---|---|---|
| De dónde sale el audio | Un reproductor de archivos (Cargar, Play, Stop) | La pista del DAW: `processBlock` ya trae la entrada en el buffer. El reproductor desaparece |
| Parámetros | Tres sliders que escriben `std::atomic` | Tres parámetros del host (`time`, `feedback`, `mix`): se automatizan y se guardan con el proyecto |
| Buffer circular | Se reserva en `prepareToPlay` | Igual, pero el host puede llamar a `prepareToPlay` varias veces (por ejemplo, si cambia el sample rate): cada vez se rehace |
| Cola | — | `getTailLengthSeconds` le avisa al host que el eco sigue sonando cuando la pista se calla |

La estructura (procesador, editor, attachments, estado) es la del [02-GainPlugin](../02-GainPlugin): ver sus comentarios.

**Códigos:** fabricante `Pas1`, plugin `Dlay`.

## Compilar

Antes: tener instalado lo de [REQUISITOS.md](../../../REQUISITOS.md). JUCE se busca igual que en los demás ejemplos
(Projucer: *Global Path*; CMake: la carpeta `JUCE` al lado de `PAS-1`, o `-DJUCE_PATH`).

### Con Projucer
1. Abrir `DelayPlugin.jucer`, elegir el exportador (Xcode, Visual Studio 2022, Visual Studio 2026 o Linux Makefile) y *Save and Open in IDE*.
2. Compilar:
   - **Xcode:** esquema *DelayPlugin - All* y *Product → Build*. Para probarlo, esquema *DelayPlugin - Standalone Plugin* y ▶.
   - **Visual Studio:** *Compilar → Compilar solución*. Para probarlo, clic derecho en *DelayPlugin_StandalonePlugin → Establecer como proyecto de inicio* y F5.
   - **Linux:** `cd Builds/LinuxMakefile && make`.

| Exportador | Dónde queda cada formato (con *Debug*) |
|---|---|
| Xcode | `Builds/MacOSX/build/Debug/` → `DelayPlugin.vst3`, `DelayPlugin.component` (AU), `DelayPlugin.app` |
| Visual Studio 2022 | `Builds\VisualStudio2022\x64\Debug\VST3\DelayPlugin.vst3` y `...\x64\Debug\Standalone Plugin\DelayPlugin.exe` |
| Visual Studio 2026 | igual, en `Builds\VisualStudio2026\` |
| Linux Makefile | `Builds/LinuxMakefile/build/DelayPlugin.vst3` y `Builds/LinuxMakefile/build/DelayPlugin` |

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
| macOS | `build/DelayPlugin_artefacts/VST3/DelayPlugin.vst3`, `.../AU/DelayPlugin.component`, `.../Standalone/DelayPlugin.app` |
| Windows | `build\DelayPlugin_artefacts\Debug\VST3\DelayPlugin.vst3` y `...\Debug\Standalone\DelayPlugin.exe` |
| Linux | `build/DelayPlugin_artefacts/VST3/DelayPlugin.vst3` y `.../Standalone/DelayPlugin` |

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
auval -v aufx Dlay Pas1      # aufx = efecto
```

## Probarlo sin DAW

Con el **Standalone**: como es un efecto, procesa la entrada de la placa (micrófono). Arranca con la entrada muda para no acoplar:
**con auriculares puestos**, en *Options → Audio/MIDI Settings...* desactivá *Mute audio input*.
También se puede cargar en el AudioPluginHost de JUCE (ver el [README del 02](../02-GainPlugin/README.md#probarlo-sin-daw)).
