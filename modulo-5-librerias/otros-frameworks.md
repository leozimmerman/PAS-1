# Otros frameworks de audio

Todo lo que hicimos en JUCE pasó por el mismo lugar: una función que el sistema llama una y otra vez
con un bloque de muestras (`getNextAudioBlock` en las apps, `processBlock` en los plugins).
**Todos los frameworks de audio en C/C++ tienen esa función**: cambia el nombre, cambia cómo vienen
ordenadas las muestras, pero el algoritmo que va adentro es el mismo.

Para verlo, en todos los ejemplos de abajo hacemos lo mismo: la **ganancia** del
[03-GainPan](../modulo-2-buffer/ejemplos/03-GainPan) del módulo 2 (cada muestra × `gain`).
No son proyectos para compilar: solo la firma del callback y el loop. Para armar un proyecto, seguí el link de cada uno.

## Resumen

| Framework | Lenguaje | Callback | Bloque o muestra | Datos | Plataformas | Link |
|---|---|---|---|---|---|---|
| JUCE (app) | C++ | `getNextAudioBlock` | bloque | por canal, `float` | Mac, Windows, Linux, iOS, Android | [juce.com](https://juce.com) |
| JUCE (plugin) | C++ | `processBlock` | bloque | por canal, `float` | Mac, Windows, Linux | [juce.com](https://juce.com) |
| miniaudio | C | `data_callback` (el nombre lo elegís vos) | bloque | intercalado, `float` (u otros formatos) | Mac, Windows, Linux, iOS, Android, web | [miniaud.io](https://miniaud.io) |
| PortAudio | C | `PaStreamCallback` | bloque | intercalado (o por canal con `paNonInterleaved`), `float` (u otros) | Mac, Windows, Linux | [portaudio.com](https://portaudio.com) |
| RtAudio | C++ | `RtAudioCallback` | bloque | intercalado (o por canal con `RTAUDIO_NONINTERLEAVED`), `float` (u otros) | Mac, Windows, Linux | [github.com/thestk/rtaudio](https://github.com/thestk/rtaudio) |
| Pure Data (external) | C | *perform routine* | bloque (64 muestras por defecto) | por canal, `t_sample` (`float`; `double` en Pd de 64 bits) | Mac, Windows, Linux | [externals-howto](https://github.com/pure-data/externals-howto) |
| Max/MSP (external) | C | `perform64` | bloque | por canal, `double` | Mac, Windows | [max-sdk](https://github.com/Cycling74/max-sdk) |
| VCV Rack (módulo) | C++ | `process` | **muestra** | voltajes `float` (±5 V el audio) | Mac, Windows, Linux | [Plugin Development Tutorial](https://vcvrack.com/manual/PluginDevelopmentTutorial) |
| openFrameworks | C++ | `audioOut` | bloque | intercalado, `float` | Mac, Windows, Linux, iOS, Android | [openframeworks.cc](https://openframeworks.cc) |
| Daisy (Electrosmith) | C++ | `AudioCallback` (el nombre lo elegís vos) | bloque | por canal, `float` | hardware (placa Daisy) | [daisy.audio](https://daisy.audio) · [libDaisy](https://github.com/electro-smith/libDaisy) |
| Bela | C++ | `render` | bloque | intercalado por defecto (con `audioRead` / `audioWrite` no importa), `float` | hardware (placa Bela) | [learn.bela.io](https://learn.bela.io) |
| CLAP (plugin) | C | `process` | bloque | por canal, `float` o `double` | Mac, Windows, Linux | [cleveraudio.org](https://cleveraudio.org) · [github.com/free-audio/clap](https://github.com/free-audio/clap) |
| TouchDesigner (C++ CHOP) | C++ | `execute` | bloque (lo que dure el cuadro) | por canal, `float` | Mac, Windows | [Write a CPlusPlus Plugin](https://docs.derivative.ca/Write_a_CPlusPlus_Plugin) |

**Por canal o intercalado.** "Por canal" quiere decir un array de muestras para cada canal (`L L L L…` y `R R R R…`),
como el `AudioBuffer` de JUCE. "Intercalado" quiere decir un solo array con los canales mezclados de a una muestra:
`L R L R L R…`. Ahí, la muestra `i` del canal `c` está en la posición `i * numCanales + c`.

```
Por canal:     canal 0: [L0 L1 L2 L3]      Intercalado:  [L0 R0 L1 R1 L2 R2 L3 R3]
               canal 1: [R0 R1 R2 R3]                      0  1  2  3  4  5  6  7
```

En los fragmentos, `gain` es una variable que otra parte del programa cambia (un slider, un parámetro).
Si la cambia otro hilo, tiene que ser un `std::atomic` (ver el ejemplo 02-RmsMeter del módulo 2).

## JUCE (la referencia)

App (`AudioAppComponent`), como el 03-GainPan:

```cpp
void MainComponent::getNextAudioBlock (const juce::AudioSourceChannelInfo& bufferToFill)
{
    auto* buffer = bufferToFill.buffer;
    float g = gain;

    for (int channel = 0; channel < buffer->getNumChannels(); ++channel)
    {
        for (int i = 0; i < bufferToFill.numSamples; ++i)
        {
            int index = bufferToFill.startSample + i;
            float sample = buffer->getSample (channel, index);
            buffer->setSample (channel, index, sample * g);
        }
    }
}
```

Plugin, como el 02-GainPlugin del módulo 4 (el buffer empieza en 0 y ya trae la entrada):

```cpp
void GainPluginProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    float g = gain->load();

    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
        for (int i = 0; i < buffer.getNumSamples(); ++i)
            buffer.setSample (channel, i, buffer.getSample (channel, i) * g);
}
```

El sample rate llega antes, en `prepareToPlay (int samplesPerBlockExpected, double sampleRate)`.

## miniaudio

Una librería de audio en C, en **un solo archivo** (`miniaudio.h`): se agrega al proyecto y listo.
Muy cómoda para apps chicas sin GUI. Los datos vienen **intercalados** y sin tipo (`void*`):
el formato lo elegiste vos al configurar el dispositivo.

```c
// Se configuró con: config.playback.format = ma_format_f32;  (float)
//                   config.capture.format  = ma_format_f32;
//                   config.dataCallback    = data_callback;
// (dispositivo "duplex": entrada y salida, para tener algo que procesar)
void data_callback (ma_device* pDevice, void* pOutput, const void* pInput, ma_uint32 frameCount)
{
    const float* in  = (const float*) pInput;   // convertimos el void* al formato elegido
    float*       out = (float*) pOutput;
    ma_uint32 numChannels = pDevice->playback.channels;

    // frameCount = cantidad de "frames" (un frame = una muestra de cada canal)
    for (ma_uint32 i = 0; i < frameCount; ++i)
        for (ma_uint32 c = 0; c < numChannels; ++c)
            out[i * numChannels + c] = in[i * numChannels + c] * gain;   // intercalado
}
```

El sample rate: `pDevice->sampleRate`. Los datos propios (en vez de una variable global) van en `pDevice->pUserData`.

## PortAudio

La librería clásica en C para entrada y salida de audio (Audacity la usa). Callback por bloque, **intercalado** por defecto.

```c
// Se abrió con Pa_OpenDefaultStream (&stream, 2, 2, paFloat32, 48000, 256, gainCallback, NULL);
//                                    entradas, salidas, formato, sr, tamaño de bloque, callback, userData
int gainCallback (const void* input, void* output,
                  unsigned long frameCount,
                  const PaStreamCallbackTimeInfo* timeInfo,
                  PaStreamCallbackFlags statusFlags,
                  void* userData)
{
    const float* in  = (const float*) input;
    float*       out = (float*) output;
    int numChannels = 2;

    for (unsigned long i = 0; i < frameCount; ++i)
        for (int c = 0; c < numChannels; ++c)
            out[i * numChannels + c] = in[i * numChannels + c] * gain;   // intercalado

    return paContinue;   // paComplete o paAbort para terminar
}
```

El sample rate lo elegís vos al abrir el stream.

## RtAudio

Parecida a PortAudio pero en C++. Ojo: **la salida viene primero** y la entrada después.

```cpp
// Se abrió con audio.openStream (&outParams, &inParams, RTAUDIO_FLOAT32, 48000, &bufferFrames, &gainCallback);
int gainCallback (void* outputBuffer, void* inputBuffer,
                  unsigned int nFrames,
                  double streamTime,
                  RtAudioStreamStatus status,
                  void* userData)
{
    const float* in  = (const float*) inputBuffer;
    float*       out = (float*) outputBuffer;
    int numChannels = 2;

    for (unsigned int i = 0; i < nFrames; ++i)
        for (int c = 0; c < numChannels; ++c)
            out[i * numChannels + c] = in[i * numChannels + c] * gain;   // intercalado

    return 0;   // 0 = seguir; 1 = parar; 2 = abortar
}
```

## Pure Data: un external

Un *external* es un objeto nuevo para Pd escrito en C (un `gain~` propio). El audio pasa por la
***perform routine***, que recibe todos sus datos empaquetados en un array `w` (en el orden en que los
registramos con `dsp_add`). Los datos van **por canal**: un array por inlet/outlet de señal.

```c
// Se registra cuando se prende el DSP: le pasamos el objeto, la entrada, la salida y el tamaño del bloque.
void gain_tilde_dsp (t_gain_tilde* x, t_signal** sp)
{
    dsp_add (gain_tilde_perform, 4, x, sp[0]->s_vec, sp[1]->s_vec, sp[0]->s_n);
}

t_int* gain_tilde_perform (t_int* w)
{
    t_gain_tilde* x   = (t_gain_tilde*) (w[1]);   // el objeto (tiene el gain)
    t_sample*     in  = (t_sample*) (w[2]);       // inlet de señal
    t_sample*     out = (t_sample*) (w[3]);       // outlet de señal
    int           n   = (int) (w[4]);             // muestras del bloque

    for (int i = 0; i < n; ++i)
        out[i] = in[i] * x->gain;

    return (w + 5);   // 1 + la cantidad de argumentos que pasamos a dsp_add
}
```

El sample rate: `sp[0]->s_sr` en el método `dsp`, o `sys_getsr()`.

## Max/MSP: un external

Igual que en Pd, pero en Max: la función se llama `perform64`, se registra en `dsp64` y las muestras son **`double`**.
Un array por canal (`ins[0]`, `outs[0]`…).

```c
// dsp64 se llama al prender el audio: acá llega el sample rate.
void gain_dsp64 (t_gain* x, t_object* dsp64, short* count, double samplerate, long maxvectorsize, long flags)
{
    object_method (dsp64, gensym ("dsp_add64"), x, gain_perform64, 0, NULL);
}

void gain_perform64 (t_gain* x, t_object* dsp64, double** ins, long numins,
                     double** outs, long numouts, long sampleframes, long flags, void* userparam)
{
    double* in  = ins[0];
    double* out = outs[0];

    for (long i = 0; i < sampleframes; ++i)
        out[i] = in[i] * x->gain;
}
```

## VCV Rack: una muestra por llamada

Acá está el contraste: en VCV Rack, `process` **no recibe un bloque, se llama una vez por muestra**
(48000 veces por segundo a 48 kHz). Y no hay muestras entre -1 y 1 sino **voltajes**, como en un modular
(el audio va de -5 V a +5 V): se leen y se escriben de a una con `getVoltage` y `setVoltage`.

Si queremos usar el mismo loop que en los demás, podemos **juntar un bloque nosotros**: `process` guarda cada muestra
en un buffer propio y, cuando junta 64, llama a una función `processBlock` con el loop de siempre.

```cpp
struct GainModule : Module
{
    static constexpr int blockSize = 64;
    float inBlock[blockSize]  = {};
    float outBlock[blockSize] = {};
    int position = 0;                                   // en qué muestra del bloque vamos

    // El algoritmo: el mismo loop que en JUCE, miniaudio, Pd...
    void processBlock (const float* input, float* output, int numSamples, float gain)
    {
        for (int i = 0; i < numSamples; ++i)
            output[i] = input[i] * gain;
    }

    // Rack llama a esto una vez por muestra
    void process (const ProcessArgs& args) override
    {
        inBlock[position] = inputs[IN_INPUT].getVoltage() / 5.0f;    // voltios -> entre -1 y 1
        outputs[OUT_OUTPUT].setVoltage (outBlock[position] * 5.0f);  // sale lo que calculó el bloque anterior

        if (++position == blockSize)                    // ya tenemos un bloque completo
        {
            processBlock (inBlock, outBlock, blockSize, params[GAIN_PARAM].getValue());
            position = 0;
        }
    }
};
```

El precio es **latencia**: la salida va un bloque atrasada (64 muestras, 1,3 ms a 48 kHz), porque recién podemos procesar
cuando el bloque está completo. Es lo mismo que pasa con la placa de audio en JUCE: el tamaño de bloque es latencia.
El sample rate llega en cada llamada: `args.sampleRate` (y `args.sampleTime` = 1 / sr).

## openFrameworks

openFrameworks es un framework de C++ para arte y gráficos (parecido a Processing). El audio llega a
`audioOut` en un `ofSoundBuffer`, **intercalado**.

```cpp
// En setup():  settings.setOutListener (this);  settings.sampleRate = 48000;
//              settings.numOutputChannels = 2;  settings.bufferSize = 256;  soundStream.setup (settings);
void ofApp::audioOut (ofSoundBuffer& buffer)
{
    for (size_t i = 0; i < buffer.getNumFrames(); ++i)
        for (size_t c = 0; c < buffer.getNumChannels(); ++c)
            buffer.getSample (i, c) *= gain;   // getSample (frame, canal) hace la cuenta i * canales + c
}
```

`audioOut` solo genera (como nuestras apps de síntesis): para procesar una entrada se usa también `audioIn (ofSoundBuffer&)`.
El sample rate: `buffer.getSampleRate()`.

## Daisy (Electrosmith)

Daisy es una placa para hacer pedales, módulos de Eurorack y sintes. El código es C++ que corre en la placa
(sin sistema operativo). El callback recibe **un array por canal**, como JUCE.

```cpp
using namespace daisy;
DaisySeed hw;

void AudioCallback (AudioHandle::InputBuffer in, AudioHandle::OutputBuffer out, size_t size)
{
    for (size_t i = 0; i < size; ++i)
    {
        out[0][i] = in[0][i] * gain;   // canal izquierdo
        out[1][i] = in[1][i] * gain;   // canal derecho
    }
}

int main (void)
{
    hw.Init();
    hw.StartAudio (AudioCallback);   // desde acá, la placa llama a AudioCallback
    while (1) {}
}
```

El sample rate: `hw.AudioSampleRate()`. Para los sonidos (osciladores, filtros, envolventes) está la librería [DaisySP](https://github.com/electro-smith/DaisySP).

## Bela

Bela es una placa (basada en BeagleBone) para instrumentos y audio interactivo con latencia muy baja.
Tiene `setup`, `render` y `cleanup`, como `prepareToPlay`, `getNextAudioBlock` y `releaseResources`.
Con `audioRead` / `audioWrite` no hace falta saber cómo están ordenadas las muestras.

```cpp
#include <Bela.h>

bool setup (BelaContext* context, void* userData)
{
    return true;   // context->audioSampleRate ya tiene el sample rate
}

void render (BelaContext* context, void* userData)
{
    for (unsigned int n = 0; n < context->audioFrames; ++n)
        for (unsigned int ch = 0; ch < context->audioOutChannels; ++ch)
            audioWrite (context, n, ch, audioRead (context, n, ch) * gain);
}

void cleanup (BelaContext* context, void* userData) {}
```

## CLAP

CLAP es un formato de plugin abierto (como VST3 o AU), en C. Lo cargan Bitwig, REAPER y otros; JUCE todavía
no lo exporta directo. Los datos vienen **por canal** y pueden ser `float` (`data32`) o `double` (`data64`).

```c
clap_process_status gain_process (const clap_plugin_t* plugin, const clap_process_t* process)
{
    uint32_t numSamples  = process->frames_count;
    uint32_t numChannels = process->audio_outputs[0].channel_count;

    for (uint32_t c = 0; c < numChannels; ++c)
    {
        const float* in  = process->audio_inputs[0].data32[c];
        float*       out = process->audio_outputs[0].data32[c];

        for (uint32_t i = 0; i < numSamples; ++i)
            out[i] = in[i] * gain;
    }

    return CLAP_PROCESS_CONTINUE;
}
```

El sample rate llega antes, en `activate (plugin, sample_rate, min_frames_count, max_frames_count)`.
Los parámetros y el MIDI llegan como eventos (`process->in_events`), no en el buffer.

## TouchDesigner: C++ CHOP

Lo armamos completo en [`ejemplos/02-RmsCHOP`](ejemplos/02-RmsCHOP). La función es `execute`; la entrada es
otro CHOP (un array por canal) y la salida, `output->channels[canal][muestra]`.

```cpp
void GainCHOP::execute (CHOP_Output* output, const OP_Inputs* inputs, void* reserved)
{
    const OP_CHOPInput* input = inputs->getInputCHOP (0);
    float g = (float) inputs->getParDouble ("Gain");   // un parámetro del CHOP

    for (int c = 0; c < output->numChannels; ++c)
        for (int i = 0; i < output->numSamples; ++i)
            output->channels[c][i] = input->getChannelData (c)[i] * g;
}
```

## Qué cambia y qué no

**Cambia el envoltorio:**

- **Por canal o intercalado:** JUCE, Pd, Max, Daisy, CLAP y TouchDesigner dan un array por canal; miniaudio,
  PortAudio, RtAudio y openFrameworks dan uno solo intercalado (`i * numCanales + c`).
- **`float` o `double`:** casi todos usan `float`; Max usa `double`, CLAP puede usar cualquiera de los dos.
  En las librerías de C los datos vienen como `void*` y hay que convertirlos al formato que pediste.
- **Bloque o muestra:** casi todos dan un bloque; VCV Rack llama una vez por muestra.
- **Quién avisa el sample rate:** una función que se llama antes (`prepareToPlay`, `dsp64`, `activate`, `setup`),
  un dato que viene en cada llamada (`args.sampleRate` en VCV Rack) o lo elegís vos al abrir el dispositivo (PortAudio, RtAudio, miniaudio).
- **La inicialización:** en JUCE la clase ya está armada; en las librerías de C hay que abrir el dispositivo,
  registrar la función y arrancar el stream a mano. Y en todos, el callback corre en el hilo de audio:
  nada de reservar memoria, abrir archivos ni esperar (lo mismo que en JUCE).

**No cambia el algoritmo:** recorrer las muestras y hacer la cuenta. La ganancia, el RMS, el suavizado, el filtro de
primer orden, el delay con buffer circular o el oscilador por tabla se escriben igual en todos.

**Por eso conviene escribirlo aparte, con una interfaz que no dependa del framework.** La librería del
[`01-PasRms`](ejemplos/01-PasRms) está hecha con JUCE por dentro, pero su header público no tiene nada de JUCE:
recibe `const float*` + cantidad de muestras, y eso se puede sacar de cualquiera de estos frameworks:

```cpp
pas::RmsMeter meter;   // meter.prepare (numCanales) al empezar

// JUCE (processBlock):
meter.process (buffer.getReadPointer (c), buffer.getNumSamples(), c);

// Daisy:
meter.process (in[c], (int) size, c);

// TouchDesigner (execute):
meter.process (input->getChannelData (c), input->numSamples, c);

// CLAP:
meter.process (process->audio_inputs[0].data32[c], (int) process->frames_count, c);
```

Con los intercalados (miniaudio, PortAudio, RtAudio, openFrameworks) primero hay que separar cada canal en su propio
array (o pedir el modo por canal, si el framework lo tiene). Con Max, convertir los `double` a `float`.
Con VCV Rack, juntar las muestras en un buffer hasta tener un bloque, como en el ejemplo de arriba.

Dos aclaraciones sobre usar la librería **ya compilada** (`libPasRms.a` / `PasRms.lib`, como hace el CHOP del 02):

- **En un proyecto JUCE** (la línea de `processBlock` de arriba), no conviene linkearla: lleva JUCE adentro y el proyecto tendría JUCE dos veces.
  Ahí se agrega `src/RmsMeter.cpp` al proyecto y se compila junto con el resto.
- **En hardware** (Daisy, y en general cualquier otro procesador), la librería compilada para la computadora no sirve, y JUCE no está pensado
  para un microcontrolador: se reutiliza la cuenta (el código), no el archivo compilado.
