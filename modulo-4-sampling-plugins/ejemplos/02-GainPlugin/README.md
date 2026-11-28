# GainPlugin

El plugin más simple posible: un efecto con **un solo parámetro, Gain** (de 0 a 1), que multiplica cada muestra.
El procesamiento es el mismo del 03-GainPan del módulo 2: lo que cambia es todo lo que lo rodea.

| | App (módulos 2 y 3) | Plugin |
|---|---|---|
| Quién arranca | `Main.cpp` crea la ventana | El host (DAW) llama a `createPluginFilter()` |
| Clases | `MainComponent` (ventana + audio) | `PluginProcessor` (audio, parámetros, estado) y `PluginEditor` (ventana) |
| Placa de audio y MIDI | La abre la app (`setAudioChannels`, `deviceManager`) | Son del host: el plugin declara sus **buses** de entrada y salida |
| Calcular audio | `getNextAudioBlock`: llenamos el buffer | `processBlock`: el buffer ya trae el audio de la pista y lo modificamos |
| Parámetros | Un slider escribe un `std::atomic` | `AudioParameterFloat` en un `AudioProcessorValueTreeState`: el host lo ve, lo **automatiza** y lo guarda; el slider se conecta con un `SliderAttachment` |
| Ventana | Vive lo que dura la app | El host la crea y la destruye al abrirla y cerrarla; el procesador sigue sonando |
| Estado | Se pierde al cerrar | `getStateInformation` / `setStateInformation`: se guarda en el proyecto del DAW |

Se compila en tres **formatos**: **VST3** (casi todos los DAW), **AU** (Logic, GarageBand; solo Mac) y **Standalone**
(el plugin como app, para probarlo sin DAW: trae su propia ventana de configuración de audio).

### Los códigos del plugin
Cada plugin se identifica con dos códigos de 4 caracteres (en el `CMakeLists.txt` y en Projucer, *Plugin Manufacturer Code* y *Plugin Code*):

- **Fabricante:** `Pas1`. Tiene que tener al menos una mayúscula.
- **Plugin:** `Gain`. Tiene que tener exactamente una mayúscula.

El host los usa para reconocer el plugin, por ejemplo al abrir un proyecto. **Si armás tu propio plugin a partir de este, cambiá los dos**
(y el nombre): dos plugins con los mismos códigos se confunden entre sí.

## Compilar

Antes: tener instalado lo de [REQUISITOS.md](../../../REQUISITOS.md).

### Dónde tiene que estar JUCE
- **Projucer:** no importa dónde esté el ejemplo. El `.jucer` toma JUCE del *Global Path* de Projucer
  (*Global Paths → Path to JUCE*), que se configura una sola vez.
- **CMake:** el `CMakeLists.txt` busca JUCE en `../../../../JUCE`, es decir, la carpeta `JUCE` al lado de `PAS-1`.
  Si copiaste el ejemplo a otro lugar, decile dónde está JUCE con `cmake -B build -DJUCE_PATH=/ruta/a/JUCE`
  (en Windows, con barras `/`). Si no lo encuentra, descarga JUCE 9.0.5 de GitHub.

### Con Projucer
1. Abrir `GainPlugin.jucer`, elegir el exportador (Xcode, Visual Studio 2022, Visual Studio 2026 o Linux Makefile) y *Save and Open in IDE*.
2. Compilar:
   - **Xcode:** esquema *GainPlugin - All* y *Product → Build*. Para probarlo, esquema *GainPlugin - Standalone Plugin* y ▶.
   - **Visual Studio:** *Compilar → Compilar solución*. Para probarlo, clic derecho en *GainPlugin_StandalonePlugin → Establecer como proyecto de inicio* y F5.
   - **Linux:** `cd Builds/LinuxMakefile && make`.

| Exportador | Dónde queda cada formato (con *Debug*; con *Release*, lo mismo cambiando la carpeta) |
|---|---|
| Xcode | `Builds/MacOSX/build/Debug/` → `GainPlugin.vst3`, `GainPlugin.component` (AU), `GainPlugin.app` |
| Visual Studio 2022 | `Builds\VisualStudio2022\x64\Debug\VST3\GainPlugin.vst3` y `...\x64\Debug\Standalone Plugin\GainPlugin.exe` |
| Visual Studio 2026 | igual, en `Builds\VisualStudio2026\` |
| Linux Makefile | `Builds/LinuxMakefile/build/GainPlugin.vst3` y `Builds/LinuxMakefile/build/GainPlugin` |

**Copia automática en Projucer (*Enable Plugin Copy Step*):** cada exportador tiene, en cada configuración (Debug/Release),
la opción *Enable Plugin Copy Step*. Si está activada, **cada vez que compilás** el IDE copia el plugin a la carpeta de plugins del sistema
(la de [Instalar](#instalar)) y pisa la versión que hubiera ahí. O sea: con Xcode, después de compilar el plugin **ya está instalado**.

- Viene **activada en Xcode y en Linux** (copia a `~/Library/Audio/Plug-Ins/VST3/`, `~/Library/Audio/Plug-Ins/Components/` y `~/.vst3/`, carpetas de tu usuario).
- Viene **desactivada en Visual Studio**: la carpeta de Windows necesita permisos de administrador. Si la activás, abrí Visual Studio como administrador o la compilación falla al copiar.
- Para cambiarla: en Projucer, *Exporters → (tu exportador) → Debug* (y *Release*) → *Enable Plugin Copy Step*,
  y después *Save and Open in IDE* para regenerar el proyecto. Ahí mismo están las carpetas de destino (*VST3 Binary Location*, *AU Binary Location*).
  En Visual Studio, *VST3 Binary Location* dice `%CommonProgramW6432%\VST3`: `%...%` es una variable de Windows que vale
  `C:\Program Files\Common Files`, o sea, en el Explorador en castellano, **Archivos de programa → Archivos comunes → VST3**.
- Ojo: si el DAW tiene el plugin cargado mientras compilás, la copia puede fallar o el DAW seguir usando la versión vieja. Cerrá el DAW (o sacá el plugin) antes de recompilar.

### Con CMake
Desde esta carpeta:

```bash
cmake -B build
cmake --build build
```

| Sistema | Dónde queda cada formato |
|---|---|
| macOS | `build/GainPlugin_artefacts/VST3/GainPlugin.vst3`, `.../AU/GainPlugin.component`, `.../Standalone/GainPlugin.app` |
| Windows | `build\GainPlugin_artefacts\Debug\VST3\GainPlugin.vst3` y `...\Debug\Standalone\GainPlugin.exe` |
| Linux | `build/GainPlugin_artefacts/VST3/GainPlugin.vst3` y `.../Standalone/GainPlugin` |

En Windows (y en Mac si generás con `-G Xcode`) hay una carpeta `Debug` o `Release` en el medio.
Con Visual Studio *Abrir una carpeta local* todo queda dentro de `out\build\x64-Debug\`.
En Linux hacen falta las [dependencias de JUCE](https://github.com/juce-framework/JUCE/blob/master/docs/Linux%20Dependencies.md).

**Copia automática en CMake:** en el `CMakeLists.txt`, `COPY_PLUGIN_AFTER_BUILD TRUE` copia el plugin a la carpeta del sistema
(la de la tabla de abajo) cada vez que compilás. Viene en `FALSE`. En Mac y Linux conviene activarlo (son carpetas de tu usuario);
en Windows, solo si abrís Visual Studio (o la terminal) **como administrador**: si no, la compilación falla al copiar.

### Debug y Release
Las tablas de arriba son para **Debug**, la configuración para desarrollar: sin optimizar, con debugger y `jassert`.
**Release** es la versión optimizada (mucho más rápida y liviana): la que usás para tocar o le pasás a otra persona.
En Windows, un plugin en Debug no carga en una computadora sin Visual Studio.

- **Xcode:** *Product → Scheme → Edit Scheme... → Run → Build Configuration → Release*. Queda en `Builds/MacOSX/build/Release/`.
- **Visual Studio:** *Release* en el desplegable de arriba. Queda en `...\x64\Release\`.
- **Linux Makefile:** `make CONFIG=Release`.
- **CMake:** `cmake --build build --config Release` (Windows) o `cmake -B build -DCMAKE_BUILD_TYPE=Release` (Mac y Linux).

Si en Debug el audio se corta, probá en Release antes de pensar que el código está mal.

## Instalar

Un plugin no se "abre": se copia a la carpeta donde el DAW lo busca.

| Sistema | VST3 | AU |
|---|---|---|
| macOS | `~/Library/Audio/Plug-Ins/VST3/` | `~/Library/Audio/Plug-Ins/Components/` |
| Windows | **Archivos de programa → Archivos comunes → VST3** (ruta real: `C:\Program Files\Common Files\VST3\`; pide permisos de administrador) | — |
| Linux | `~/.vst3/` | — |

`~` es tu carpeta de usuario. En el Finder, `~/Library` está oculta: *Ir → Ir a la carpeta...* y escribir la ruta.
El `.vst3` y el `.component` son carpetas ("bundles"): se copian enteras. El Standalone no se instala: se abre como cualquier app.

```bash
# macOS, desde esta carpeta, después de compilar con CMake
cp -R build/GainPlugin_artefacts/VST3/GainPlugin.vst3 ~/Library/Audio/Plug-Ins/VST3/
cp -R build/GainPlugin_artefacts/AU/GainPlugin.component ~/Library/Audio/Plug-Ins/Components/

# Linux
mkdir -p ~/.vst3 && cp -R build/GainPlugin_artefacts/VST3/GainPlugin.vst3 ~/.vst3/
```

En Windows, copiá la carpeta `GainPlugin.vst3` con el Explorador a **Disco local (C:) → Archivos de programa → Archivos comunes → VST3** (acepta el aviso de administrador).

**Windows: si no encontrás la carpeta `VST3`**
- **Nombres en castellano y en inglés:** el Explorador muestra **Archivos de programa** y **Archivos comunes**, pero los nombres reales
  son `Program Files` y `Common Files`. En la terminal, en CMake o en la configuración de un DAW la ruta es `C:\Program Files\Common Files\VST3`:
  `C:\Archivos de programa\...` no existe.
- **Ir directo:** pegá `C:\Program Files\Common Files\VST3` en la barra de direcciones del Explorador,
  o apretá `Windows + R` y escribí `%CommonProgramW6432%\VST3` (la misma ruta que usa Projucer).
- **Si no existe**, es que todavía no instalaste ningún plugin VST3: creala. Dentro de `Archivos comunes`,
  *Nuevo → Carpeta*, con el nombre `VST3` (pide permiso de administrador).
- **No es** `Program Files (x86)\Common Files\VST3`: esa es para plugins de 32 bits, y los nuestros son de 64.

### Que el DAW lo encuentre
- Casi todos los DAW buscan plugins nuevos al abrirse; si no aparece, buscá **Rescan** en las preferencias de plugins
  (Ableton: *Preferences → Plug-ins*, con *Use VST3 Plug-in System Folders* activado; Reaper: *Preferences → Plug-ins → VST → Re-scan*).
- Si lo recompilás, cerrá el DAW antes de copiar: con el plugin cargado, el archivo puede estar en uso (en Windows, no deja copiar).
- El plugin aparece con el fabricante **PAS1**.

### macOS: AU, firma y Gatekeeper
- **Firma:** en las Mac con Apple Silicon todo código tiene que estar firmado. JUCE ya lo firma "ad-hoc" al compilar
  (alcanza para usarlo en tu Mac).
- **Cuarentena:** un plugin que **descargaste** o te pasaron (zip, mail, Drive) queda en cuarentena y macOS lo bloquea.
  Si compilaste vos, no pasa. Para destrabarlo:
  ```bash
  xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/GainPlugin.vst3
  codesign --force --deep -s - ~/Library/Audio/Plug-Ins/VST3/GainPlugin.vst3   # si sigue sin cargar: lo firma ad-hoc de nuevo
  ```
- **Validar el AU:** Logic y GarageBand solo cargan los AU que pasan `auval`. Con el `.component` ya copiado:
  ```bash
  auval -v aufx Gain Pas1      # aufx = efecto, Gain = Plugin Code, Pas1 = Manufacturer Code
  ```
  Tiene que terminar en `AU VALIDATION SUCCEEDED`.
- **Caché de AU:** macOS recuerda los AU que ya vio. Si recompilaste y el DAW (o `auval`) sigue viendo la versión vieja, o no lo encuentra:
  ```bash
  killall -9 AudioComponentRegistrar
  ```
  y volvé a abrir el DAW (en Logic: *Logic Pro → Settings → Plug-in Manager → Reset & Rescan Selection*).

## Probarlo sin DAW

- **Standalone:** el `GainPlugin.app` / `GainPlugin.exe` / `GainPlugin` de las tablas. Como es un efecto, procesa la **entrada** de la placa
  (micrófono): en *Options → Audio/MIDI Settings...* elegí entrada y salida. Para no acoplarse, arranca con la entrada muda:
  **con auriculares puestos**, desactivá *Mute audio input*.
  Ojo: el Standalone no prueba lo que es propio de un plugin (automatización, guardar el estado en un proyecto).
- **AudioPluginHost de JUCE:** un host mínimo para cargar plugins y conectarlos. Está en `JUCE/extras/AudioPluginHost/`:
  1. Abrir `AudioPluginHost.jucer` en Projucer y *Save and Open in IDE*, o directamente el proyecto ya generado en `Builds/`
     (`Builds/MacOSX/AudioPluginHost.xcodeproj`, `Builds/VisualStudio2022/AudioPluginHost.sln`, `Builds/LinuxMakefile`).
  2. Compilarlo y ejecutarlo. Queda en `Builds/MacOSX/build/Debug/AudioPluginHost.app`,
     `Builds\VisualStudio2022\x64\Debug\App\AudioPluginHost.exe` o `Builds/LinuxMakefile/build/AudioPluginHost`.
  3. *Options → Edit the List of Available Plug-ins... → Scan for new or updated VST3 plug-ins* (busca en las carpetas de *Instalar*).
  4. Clic derecho en el fondo → elegir *GainPlugin* y conectar *Audio Input → GainPlugin → Audio Output*. Doble clic en el plugin abre su ventana.

Más detalle sobre Projucer y CMake en el [README de HelloJuce](../../../modulo-1-entorno/ejemplo/HelloJuce/README.md).
