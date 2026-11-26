# SimpleSampler

Un sampler **monofónico**: carga un archivo de audio entero en memoria y lo toca con el teclado MIDI,
más agudo o más grave según la nota. Es una app (no un plugin).

- **El sample en memoria:** *Cargar sample...* lee el archivo completo a un `AudioBuffer` (hasta 60 s).
  Hay algunos en [`audiofiles/`](../../../audiofiles). Arriba se dibuja la forma de onda y, en rojo, por dónde va la lectura.
- **Posición de lectura:** un número con decimales (`position`) que avanza un `paso` por cada muestra de salida.
- **Transposición:** `ratio = 2^((nota - notaRaiz) / 12)`. En la *nota raíz* el sample suena tal cual;
  12 notas arriba se lee al doble de velocidad (una octava más agudo y dura la mitad).
- **Sample rate:** `paso = ratio * srArchivo / srPlaca`, para que un archivo de 44100 Hz no suene desafinado en una placa a 48000 Hz.
  La línea de arriba del teclado muestra la cuenta de la última nota.
- **Interpolación lineal:** cuando la posición cae entre dos muestras, se toma un valor intermedio.
  Apagala y tocá notas graves para escuchar la diferencia.
- **Envolvente attack / release:** evita los clicks al empezar y al soltar la tecla. Al llegar al final del sample, la nota se apaga.
- **MIDI:** teclado en pantalla y teclado de hardware, como en el ejemplo 03 del módulo 3. Velocity → volumen.

## Compilar

Antes: tener instalado lo de [REQUISITOS.md](../../../REQUISITOS.md).

### Dónde tiene que estar JUCE
- **Projucer:** no importa dónde esté el ejemplo. El `.jucer` toma JUCE del *Global Path* de Projucer
  (*Global Paths → Path to JUCE*), que se configura una sola vez.
- **CMake:** el `CMakeLists.txt` busca JUCE en `../../../../JUCE`, es decir, la carpeta `JUCE` al lado de `PAS-1`:
  ```
  (cualquier carpeta)/
  ├── JUCE/
  └── PAS-1/modulo-.../ejemplos/<este ejemplo>/
  ```
  Si copiaste el ejemplo a otro lugar (por ejemplo, a tu propio repo), ese camino ya no sirve: decile dónde está JUCE
  con `cmake -B build -DJUCE_PATH=/ruta/a/JUCE` (en Windows, con barras `/`: `-DJUCE_PATH=C:/ruta/a/JUCE`).
  Si no lo encuentra, descarga JUCE 9.0.5 de GitHub: hace falta internet y la primera vez tarda.

### Con Projucer
1. La primera vez, en Projucer: *Global Paths → Path to JUCE* con la carpeta de JUCE.
2. Abrir `SimpleSampler.jucer`, elegir el exportador (Xcode, Visual Studio 2022, Visual Studio 2026 o Linux Makefile: el que coincida con tu versión de Visual Studio) y *Save and Open in IDE*.
3. Compilar y ejecutar desde el IDE.
   - **Xcode:** esquema *SimpleSampler - App* y ▶.
   - **Visual Studio:** *Depurar → Iniciar depuración* (F5).
   - **Linux:** `cd Builds/LinuxMakefile && make`, y después `./build/SimpleSampler`.

### Con CMake
Desde esta carpeta:

```bash
cmake -B build
cmake --build build
```

| Sistema | Dónde queda la app |
|---|---|
| macOS | `build/SimpleSampler_artefacts/SimpleSampler.app` (abrir con `open`) |
| Windows | `build\SimpleSampler_artefacts\Debug\SimpleSampler.exe` |
| Linux | `build/SimpleSampler_artefacts/SimpleSampler` |

En Windows también se puede abrir esta carpeta en Visual Studio (*Abrir una carpeta local*) y ejecutar *SimpleSampler.exe*.
En Linux hacen falta las [dependencias de JUCE](https://github.com/juce-framework/JUCE/blob/master/docs/Linux%20Dependencies.md).

### Debug y Release
Todo lo de arriba compila en **Debug**: sin optimizar, con debugger y `jassert`, ideal para desarrollar.
**Release** es la versión optimizada, mucho más rápida: la que usás para tocar o compartir
(en Xcode, *Edit Scheme... → Build Configuration*; en Visual Studio, el desplegable de arriba;
en CMake, `--config Release` o `-DCMAKE_BUILD_TYPE=Release`).
Más detalle en [Debug y Release](../../README.md#debug-y-release), en el README del módulo.

Más detalle en el [README de HelloJuce](../../../modulo-1-entorno/ejemplo/HelloJuce/README.md).
