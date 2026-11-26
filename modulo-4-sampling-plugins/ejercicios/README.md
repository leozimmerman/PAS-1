# TP 4 · Un plugin propio

## Objetivo

Hacer **tu propio plugin**: un efecto o un instrumento que cargues en un DAW, con parámetros que el DAW pueda
automatizar y que se acuerde de cómo lo dejaste al guardar el proyecto.

El TP tiene dos partes. La **Parte 1** es armar el entorno: que puedas compilar un plugin, instalarlo y abrirlo en un DAW.
La **Parte 2** es el plugin propio, libre, sobre cualquier tema de los cuatro módulos.

## Parte 1 · El entorno para plugins

### 1. Un plugin del módulo en un DAW

Compilá el [`02-GainPlugin`](../ejemplos/02-GainPlugin) (o cualquier otro plugin del módulo), instalalo y abrilo en un DAW.
Cómo compilarlo, dónde queda y a qué carpeta copiarlo está en el [README del 02](../ejemplos/02-GainPlugin/README.md)
y en la sección [Plugins](../README.md#plugins) del README del módulo.

**DAW sugerido: [Reaper](https://www.reaper.fm/download.php).** Anda en Mac, Windows y Linux, pesa poco y la versión de evaluación
es gratis y completa. Las preferencias están en *Options → Preferences...* (`Ctrl + P`; en Mac, en el menú *REAPER*, `Cmd + ,`).
Cuando lo abras por primera vez, configurá la placa de audio en *Preferences → Audio → Device*.

Para que Reaper encuentre tu plugin:

1. *Preferences → Plug-ins → VST*.
2. En *VST plug-in paths* tiene que estar la carpeta de VST3 de tu sistema (la de la tabla de [Plugins](../README.md#plugins)).
   Si no está, agregala con *Edit path list... → Add path...*.
3. *Re-scan* para buscar plugins nuevos. Si recompilaste y Reaper sigue con la versión vieja, cerrá Reaper, copiá el plugin otra vez
   y usá *Clear cache/re-scan*.
4. En una pista: botón **FX** → buscá por el nombre o por el fabricante (**PAS1**).
   - Para un **efecto**, poné un archivo de audio en la pista (arrastralo desde la carpeta [`audiofiles/`](../../audiofiles)).
   - Para un **instrumento**, *Insert → New MIDI item* en la pista, doble clic para escribir notas, y armá la pista
     (botón rojo) con la entrada MIDI de tu teclado si tenés uno.
5. **Automatizar un parámetro:** en la ventana del plugin, *Param → Show in track controls*, o el botón **Trim/Envelope** de la pista.

En Mac, Reaper también lee los AU (*Preferences → Plug-ins → AU*).

**Sin DAW:** el **Standalone** del plugin o el **AudioPluginHost** de JUCE sirven para probarlo
(ver [Probarlo sin DAW](../ejemplos/02-GainPlugin/README.md#probarlo-sin-daw)). Pero para probar la automatización y el estado guardado
en un proyecto hace falta un host de verdad: el AudioPluginHost sirve (guarda el estado en sus archivos `.filtergraph`); el Standalone, no.

### 2. Un plugin en blanco, desde cero

Creá un plugin nuevo con Projucer, **fuera de este repo**, en una carpeta de tu propio repositorio de Git:

1. *File → New Project...* → a la izquierda, **Plug-In → Basic**.
2. Completá:
   - **Project Name:** el nombre de tu plugin (sin espacios ni tildes, por ejemplo `MiPrimerPlugin`).
   - **Modules:** dejá los que vienen. En JUCE 9 la plantilla ya incluye `juce_audio_plugin_client` y `juce_audio_processors_headless`.
   - **Path to Modules:** dejalo como está (toma el *Global Path* de Projucer, el mismo de los ejemplos).
   - **Exporters:** el de tu sistema (Xcode, Visual Studio 2022 o 2026, Linux Makefile). Podés agregar otros después.
3. *Create Project...* y elegí la carpeta.
4. En **Project Settings** (el engranaje arriba a la izquierda):
   - **Plugin Formats:** VST3 y Standalone. En Mac, también AU. (En Windows y Linux, AU se ignora.)
   - **Plugin Characteristics:** nada para un efecto. Para un instrumento, *Plugin is a Synth* y *Plugin MIDI Input*.
   - **Plugin Manufacturer:** tu nombre o el de tu proyecto.
   - **Plugin Manufacturer Code:** 4 caracteres, **al menos una mayúscula**. Inventá uno tuyo: **no uses `Pas1`** ni el `Manu` que viene por defecto.
   - **Plugin Code:** 4 caracteres, **exactamente una mayúscula**, distinto para cada plugin que hagas.
   - **Company Name** y **Bundle Identifier** (por ejemplo `com.tunombre.MiPrimerPlugin`).
5. *Save and Open in IDE*, compilalo, instalalo y abrilo en tu DAW. Tiene que aparecer una ventana que dice "Hello World!".

Dos cosas que no trae la plantilla:

- **`.gitignore`:** copiá el de cualquier ejemplo del módulo (es un archivo oculto) a la carpeta del proyecto, antes del primer commit.
- **`CMakeLists.txt`:** Projucer no lo genera. Si preferís CMake, copiá el del [`02-GainPlugin`](../ejemplos/02-GainPlugin/CMakeLists.txt)
  y cambiá el nombre, los códigos y la lista de archivos.

Los códigos del plugin identifican a tu plugin en el DAW: si dos plugins tienen los mismos, el DAW los confunde
(por ejemplo, tu plugin aparece con los parámetros de otro). Si tu plugin sale de un ejemplo del módulo, **cambiá los dos códigos y el nombre**.

Cuando el plugin en blanco se abre en tu DAW, el entorno está listo: seguí con la Parte 2.

## Parte 2 · El plugin

Desarrollá un plugin propio, un efecto o un instrumento, sobre lo que vimos en cualquiera de los cuatro módulos
o sobre otro tema del programa de la materia (está más abajo).

### Punto de partida

Elegí uno:

- El **plugin en blanco** de la Parte 1.
- Un **ejemplo del módulo**: [`02-GainPlugin`](../ejemplos/02-GainPlugin) (efecto mínimo), [`03-DelayPlugin`](../ejemplos/03-DelayPlugin),
  [`04-SynthPlugin`](../ejemplos/04-SynthPlugin) o [`05-SamplerPlugin`](../ejemplos/05-SamplerPlugin). Copiá la carpeta entera
  (con el `.gitignore`) a tu repositorio y cambiá el nombre y los dos códigos:
  - **Projucer:** en *Project Settings*, *Project Name*, *Plugin Manufacturer Code* y *Plugin Code*.
  - **CMake:** en el `CMakeLists.txt`, el nombre del proyecto, `PLUGIN_MANUFACTURER_CODE` y `PLUGIN_CODE`.
  - Fuera de `PAS-1`, CMake ya no encuentra JUCE solo: `cmake -B build -DJUCE_PATH=/ruta/a/JUCE`.

Partir de un ejemplo es más rápido: ya trae parámetros, attachments y estado. Partir de la plantilla es más trabajo,
pero la armás vos: usá el 02 como guía para lo que le falta.

### Dónde va cada cosa

Un plugin son dos clases: el **procesador** (`PluginProcessor.h/.cpp`: audio, parámetros, estado) y el **editor**
(`PluginEditor.h/.cpp`: la ventana). El editor se crea al abrir la ventana y se destruye al cerrarla; el procesador vive
mientras el plugin esté cargado. Por eso **todo lo que haya que recordar va en el procesador**.

| Dónde | Qué va | Hilo | En los ejemplos |
|---|---|---|---|
| `PluginProcessor.h` | El árbol de parámetros (`parameters`), los punteros a cada parámetro (`std::atomic<float>*`) y el estado del DSP: fases, envolvente, buffer de delay, el sample. | | 02: `gain`. 03: `delayBuffer`, `writePosition`. 05: `sampleBuffer` |
| `createParameters` | **La lista de parámetros** que ve el host: ID, nombre, rango y valor inicial de cada uno. | | 02: uno. 04: volumen y ADSR. 05: `AudioParameterInt` y `AudioParameterBool` |
| Constructor del procesador | Los buses (entrada y salida, o solo salida en un instrumento) y `getRawParameterValue` de cada parámetro. | interfaz | 02 y 04: los buses de un efecto y de un instrumento |
| `prepareToPlay` | Guardar el sample rate, reservar memoria (buffers) y poner en cero el estado. El host puede llamarlo varias veces. | audio | 03: el buffer circular. 04: fase y envolvente |
| `processBlock` | **Tu DSP.** El buffer trae la entrada (efecto) o hay que llenarlo (instrumento); `midiMessages` trae las notas del bloque. Sin pedir memoria ni abrir archivos. | audio | 03: el delay. 04: MIDI partido en tramos. 05: leer el sample |
| `getStateInformation` / `setStateInformation` | Guardar y recuperar el estado. Si todo está en `parameters`, alcanza con copiar las del 02. Algo extra (como la ruta de un archivo) se guarda como propiedad de `parameters.state`. | interfaz | 02: lo mínimo. 05: la ruta del sample |
| `isBusesLayoutSupported` | Qué canales acepta: mono o estéreo. | | 02 (efecto), 04 (instrumento) |
| `PluginEditor.h` | Los sliders, botones y labels, y un **attachment** por cada control (después del control). | | todos |
| Constructor del editor | Mostrar cada control, crear su attachment y `setSize`. Si hace falta mostrar algo que cambia (un nivel, una posición), `startTimerHz`. | interfaz | 04: el teclado. 05: el `FileChooser` y el Timer |
| `resized` / `paint` | Igual que en las apps: el layout y lo que se dibuja. | interfaz | 05: la forma de onda |
| `timerCallback` (editor) | Leer los `std::atomic` que escribe el audio, en el procesador, y mostrarlos. | interfaz | 04: el último mensaje. 05: la posición de lectura |

En la plantilla de Projucer, `processBlock` recorre los canales con `getWritePointer` (punteros): podés reemplazar ese loop por
`getSample` / `setSample`, como en los ejemplos. Los comentarios en inglés de la plantilla se pueden borrar.

### Receta: agregar un parámetro con su slider

Por ejemplo, un *drive* de 1 a 10 (el `std::tanh` del TP 2).

1. **`createParameters`** (procesador): declararlo. El ID (`"drive"`) es el nombre que usan el host, el estado y el attachment.
   ```cpp
   layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "drive", 1 }, "Drive",
                                                            juce::NormalisableRange<float> (1.0f, 10.0f, 0.01f), 1.0f));
   ```
2. **`PluginProcessor.h`**: el puntero, y en el constructor del procesador, buscarlo por su ID.
   ```cpp
   std::atomic<float>* drive = nullptr;              // en el .h
   drive = parameters.getRawParameterValue ("drive"); // en el constructor
   ```
3. **`processBlock`**: leerlo una vez por bloque y usarlo.
   ```cpp
   float d = drive->load();
   // ... en el loop de muestras:
   buffer.setSample (channel, i, std::tanh (sample * d));
   ```
4. **`PluginEditor.h`**: el slider, su label y el attachment (después del slider).
   ```cpp
   juce::Slider driveSlider;
   juce::Label  driveLabel { {}, "Drive" };
   std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> driveAttachment;
   ```
5. **Constructor del editor**: mostrarlo y conectarlo. El attachment le da al slider el rango y el valor del parámetro.
   ```cpp
   addAndMakeVisible (driveSlider);
   addAndMakeVisible (driveLabel);
   driveAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
       pluginProcessor.parameters, "drive", driveSlider);
   ```
6. **`resized`** (editor): darle un lugar, y agrandar `setSize` si no entra.

No hace falta tocar `getStateInformation`: el parámetro ya está en `parameters` y se guarda solo.
Si tu proyecto viene de la plantilla, primero agregale el árbol de parámetros y el estado copiándolos del 02.

### Reglas

- Un **plugin** que compile y se abra en tu sistema.
- Al menos **un parámetro del host** (en el árbol de parámetros) que cambie el sonido y se pueda automatizar desde el DAW.
- El **estado se guarda:** al guardar el proyecto del DAW y volver a abrirlo, el plugin queda igual (`getStateInformation` / `setStateInformation`).
- El DSP lo escribís vos, muestra por muestra, como en los módulos anteriores. De JUCE podés usar lo que usan los ejemplos
  (`AudioProcessorValueTreeState`, attachments, `MidiKeyboardComponent`, `AudioFormatManager`) y `Synthesiser`,
  pero **no** los osciladores, filtros ni efectos ya hechos de `juce::dsp`.
- En `processBlock`, nada de pedir memoria, abrir archivos ni esperar: eso va en `prepareToPlay` o en el hilo de la interfaz.

### Algunas ideas

Son solo sugerencias: podés tomar una, combinar varias o hacer otra cosa.

**Del módulo 2 · el buffer (efectos)**
- Tu **TP 2 como plugin**, si procesaba el audio.
- **Saturación** o *waveshaping* (`std::tanh`, recorte suave) con *drive* y *mix*.
- **Filtro de primer orden** pasabajos y pasaaltos, con la frecuencia de corte como parámetro.
- **Paneo** de potencia constante, o un **auto-pan** con un LFO.
- **Delay ping-pong** (el eco va de un canal al otro) o con el tiempo sincronizado al tempo del DAW (`getPlayHead`).
- **Medidor** de nivel (RMS, picos) con la medición dibujada en el editor.

**Del módulo 3 · síntesis (instrumentos)**
- Tu **TP 3 como instrumento**.
- **Dos osciladores** con *detune* o sub-oscilador; **formas de onda** elegibles con un parámetro.
- **FM** o **AM / ring modulation** entre osciladores.
- **Tremolo** o **vibrato** con LFO; un **chorus** (delay modulado) como efecto.
- **Polifonía** (más difícil) con `juce::Synthesiser`, o un **arpegiador** (efecto MIDI).

**Del módulo 4 · sampling**
- **Loop:** que el sample se repita mientras la tecla está apretada, con inicio y fin del loop como parámetros.
- **Regiones:** inicio y fin de lectura del sample, marcados sobre la forma de onda.
- **Fade out** corto al llegar al final del sample, para evitar el click.
- **Segunda voz anti-click:** al tocar una nota nueva, la anterior se apaga en unos milisegundos en vez de cortarse.
- **MIDI exacto a la muestra** en el sampler, partiendo el bloque como el 04-SynthPlugin.
- **Varios samples** asignados a distintas teclas (un *drum kit*), o **velocity** que cambie el volumen o el sample.
- **Reverse**, o un **slicer** que reparta un loop de batería en el teclado.

**Del programa de la materia**
- **Visualización** de la forma de onda del sample con **navegación por regiones** (zoom, desplazamiento).
- **Polifonía** con varias voces.
- **Modulación AM/FM** como efecto sobre la entrada.

### Licencia de JUCE

JUCE tiene doble licencia: [AGPLv3](https://www.gnu.org/licenses/agpl-3.0.html) (libre: si distribuís tu plugin, tenés que publicar
también su código bajo la misma licencia, como pasa con un repo público) o la [licencia comercial de JUCE 9](https://juce.com/legal/juce-9-licence/)
(para distribuir o vender un plugin sin publicar el código). Para el curso alcanza con la AGPLv3. Ver el `LICENSE.md` de la carpeta de JUCE.
