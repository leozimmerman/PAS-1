#include "PluginProcessor.h"
#include "PluginEditor.h"

// ==== De la app al plugin ====
//
// El sampler es el mismo del 01-SimpleSampler: archivo en memoria, transposición por velocidad de
// lectura, corrección de sample rate, interpolación lineal, attack/release. Lo que cambió:
//
//   - Es un instrumento, como el 04-SynthPlugin: solo bus de salida, y el MIDI llega en processBlock
//     (sin MidiMessageCollector ni deviceManager).
//   - El sample se carga en el PROCESADOR, aunque el botón esté en el editor. El editor se crea y se
//     destruye al abrir y cerrar la ventana: si el sample viviera ahí, se perdería al cerrarla.
//   - Sin deviceManager, el cambio de sample se protege con otro candado (ver "Cargar el sample").
//   - El estado guarda la ruta del archivo y lo vuelve a cargar al abrir el proyecto (ver "Estado").
//   - Los std::atomic de los controles ahora son parámetros del host (ver 02-GainPlugin).
//
// Los comentarios largos (transposición, interpolación, envolvente) están en el 01-SimpleSampler.

SamplerPluginProcessor::SamplerPluginProcessor()
    : AudioProcessor (BusesProperties()
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      parameters (*this, nullptr, "PARAMETERS", createParameters())
{
    formatManager.registerBasicFormats();

    volume      = parameters.getRawParameterValue ("volume");
    rootNote    = parameters.getRawParameterValue ("rootNote");
    interpolate = parameters.getRawParameterValue ("interpolate");
    attack      = parameters.getRawParameterValue ("attack");
    release     = parameters.getRawParameterValue ("release");
}

SamplerPluginProcessor::~SamplerPluginProcessor()
{
}

// Instrumento: sin entrada de audio. Salida mono o estéreo.
bool SamplerPluginProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    auto output = layouts.getMainOutputChannelSet();
    return output == juce::AudioChannelSet::mono() || output == juce::AudioChannelSet::stereo();
}

//==============================================================================
// ==== Parámetros ====
// Los mismos rangos y valores iniciales que los controles de la app. La nota raíz es un
// AudioParameterInt y la interpolación un AudioParameterBool (un sí/no).

juce::AudioProcessorValueTreeState::ParameterLayout SamplerPluginProcessor::createParameters()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    auto seconds = juce::AudioParameterFloatAttributes().withLabel ("s");

    // Cómo se muestra la nota raíz (en el slider y en el host): 60 -> "60 (C3)"
    auto noteName = juce::AudioParameterIntAttributes().withStringFromValueFunction ([] (int value, int)
    {
        return juce::String (value) + " (" + juce::MidiMessage::getMidiNoteName (value, true, true, 3) + ")";
    });

    layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "volume", 1 }, "Volumen",
                                                             juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.5f));
    layout.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "rootNote", 1 }, "Nota raiz",
                                                           24, 96, 60, noteName));
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "interpolate", 1 }, "Interpolacion lineal",
                                                            true));
    layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "attack", 1 }, "Attack",
                                                             juce::NormalisableRange<float> (0.001f, 1.0f, 0.001f), 0.005f, seconds));
    layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "release", 1 }, "Release",
                                                             juce::NormalisableRange<float> (0.005f, 2.0f, 0.001f), 0.1f, seconds));
    return layout;
}

//==============================================================================
// ==== Cargar el sample en memoria ====
//
// Igual que en la app: leer el archivo a un buffer nuevo (lento, sin molestar al audio) y después
// reemplazar el sample que usa el hilo de audio, con un candado tomado.
//
// En la app el candado era el del deviceManager (deviceManager.getAudioCallbackLock()).
// Un plugin no tiene deviceManager, pero el AudioProcessor tiene su propio candado, getCallbackLock(),
// y el host lo toma cada vez que llama a processBlock. Es lo mismo: mientras lo tenemos nosotros,
// processBlock espera.

void SamplerPluginProcessor::loadFile (const juce::File& file)
{
    std::unique_ptr<juce::AudioFormatReader> reader (formatManager.createReaderFor (file));
    if (reader == nullptr)
    {
        fileInfo = "No se pudo abrir: " + file.getFileName();
        return;
    }

    // Para no llenar la memoria, cargamos como mucho 60 segundos.
    int maxSamples = (int) (60.0 * reader->sampleRate);
    int numSamples = (int) juce::jmin ((juce::int64) maxSamples, reader->lengthInSamples);
    int numChannels = (int) juce::jmin (reader->numChannels, 2u); // mono o estéreo

    // 1. Leer el archivo a un buffer nuevo
    juce::AudioBuffer<float> newBuffer (numChannels, numSamples);
    reader->read (&newBuffer, 0, numSamples, 0, true, true);

    // 2. Reemplazar el sample que usa el hilo de audio
    {
        const juce::ScopedLock lock (getCallbackLock());

        sampleBuffer = std::move (newBuffer);
        fileSampleRate = reader->sampleRate;
        stage = Idle;
        envelope = 0.0f;
        currentNote = -1;
    }

    // 3. Anotar la ruta en el estado, para guardarla con el proyecto (ver "Estado")
    parameters.state.setProperty ("samplePath", file.getFullPathName(), nullptr);

    fileInfo = file.getFileName()
                   + "   " + juce::String (numChannels) + " canal(es)"
                   + "   " + juce::String (numSamples / fileSampleRate, 2) + " s"
                   + "   " + juce::String (fileSampleRate, 0) + " Hz";
}

//==============================================================================
// Audio

void SamplerPluginProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    stage = Idle;
    envelope = 0.0f;
}

void SamplerPluginProcessor::releaseResources()
{
}

void SamplerPluginProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    // Empezamos con silencio. En un instrumento esto es obligatorio: el buffer que manda el host
    // puede traer cualquier cosa (no hay entrada, pero la memoria no viene limpia).
    buffer.clear();

    // ==== 1. MIDI: igual que en la app, todos los mensajes al principio del bloque ====
    // (el 04-SynthPlugin muestra cómo atenderlos en su muestra exacta)
    keyboardState.processNextMidiBuffer (midiMessages, 0, buffer.getNumSamples(), true);

    for (const auto metadata : midiMessages)
        handleMidiMessage (metadata.getMessage());

    // ==== 2. Leer el sample (igual que en la app) ====
    float vol = volume->load();
    int fileLength   = sampleBuffer.getNumSamples();
    int fileChannels = sampleBuffer.getNumChannels();

    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        if (stage == Idle)
            break; // no suena nada: el resto del bloque queda en silencio

        float env = nextEnvelopeValue();

        for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
        {
            // Si el sample es mono, el canal 0 va a los dos parlantes.
            int fileChannel = juce::jmin (channel, fileChannels - 1);

            float sample = readSample (fileChannel, position);
            buffer.setSample (channel, i, sample * env * velocityGain * vol);
        }

        position += step;

        // Fin del sample: la nota se apaga (ver el 01-SimpleSampler)
        if (position >= fileLength - 1)
        {
            stage = Idle;
            envelope = 0.0f;
            currentNote = -1;
        }
    }

    shownPosition = (stage == Idle) ? -1.0 : position;
}

// ==== Posición fraccionaria e interpolación lineal (igual que en la app) ====
//   valor = a + (b - a) * frac        https://en.wikipedia.org/wiki/Linear_interpolation
float SamplerPluginProcessor::readSample (int channel, double readPosition)
{
    int   index = (int) readPosition;
    float frac  = (float) (readPosition - index);

    float a = sampleBuffer.getSample (channel, index);

    if (interpolate->load() < 0.5f)  // apagado
        return a;

    float b = sampleBuffer.getSample (channel, index + 1);
    return a + (b - a) * frac;
}

//==============================================================================
// ==== Disparo por MIDI y transposición (igual que en la app) ====
//   ratio = 2^((nota - notaRaiz) / 12)        paso = ratio * fileSampleRate / sr

void SamplerPluginProcessor::handleMidiMessage (const juce::MidiMessage& message)
{
    if (sampleBuffer.getNumSamples() < 2)
        return; // todavía no hay sample

    if (message.isNoteOn())
    {
        currentNote = message.getNoteNumber();

        int root = (int) rootNote->load();
        double ratio = std::pow (2.0, (currentNote - root) / 12.0);
        step = ratio * fileSampleRate / sr;

        position = 0.0;
        velocityGain = message.getVelocity() / 127.0f;
        stage = Attack;

        lastNote = currentNote;
    }
    else if (message.isNoteOff())
    {
        if (message.getNoteNumber() == currentNote && stage != Idle)
        {
            stage = Release;
            releaseStep = envelope / (release->load() * (float) sr);
            currentNote = -1;
        }
    }
}

//==============================================================================
// ==== Envolvente: attack y release (igual que en la app) ====

float SamplerPluginProcessor::nextEnvelopeValue()
{
    if (stage == Attack)
    {
        envelope += 1.0f / (attack->load() * (float) sr);
        if (envelope >= 1.0f)
        {
            envelope = 1.0f;
            stage = Sustain;
        }
    }
    else if (stage == Sustain)
    {
        envelope = 1.0f;
    }
    else if (stage == Release)
    {
        envelope -= releaseStep;
        if (envelope <= 0.0f)
        {
            envelope = 0.0f;
            stage = Idle;
        }
    }
    else // Idle
    {
        envelope = 0.0f;
    }

    return envelope;
}

//==============================================================================
// ==== Editor ====

juce::AudioProcessorEditor* SamplerPluginProcessor::createEditor()
{
    return new SamplerPluginEditor (*this);
}

//==============================================================================
// ==== Estado: parámetros + ruta del sample ====
//
// Como en el 02, el árbol de parámetros se guarda como XML. loadFile le agregó al árbol una
// propiedad más, "samplePath", así que la ruta viaja con el resto:
//
//   <PARAMETERS samplePath="/Users/.../guitarLick.wav">
//     <PARAM id="volume" value="0.5"/> ...
//   </PARAMETERS>
//
// Guardamos la RUTA, no el audio: el proyecto queda liviano, pero depende de que el archivo siga
// ahí. Si lo moviste, lo renombraste o abrís el proyecto en otra computadora, el plugin no lo
// encuentra y queda sin sample (el editor lo avisa). Los samplers comerciales lo resuelven
// buscando el archivo, copiándolo a la carpeta del proyecto o guardando el audio dentro del estado.

void SamplerPluginProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void SamplerPluginProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));

    if (xml == nullptr || ! xml->hasTagName (parameters.state.getType()))
        return;

    parameters.replaceState (juce::ValueTree::fromXml (*xml));

    // Volver a cargar el sample, si había uno
    juce::String path = parameters.state.getProperty ("samplePath").toString();
    if (path.isEmpty())
        return;

    juce::File file (path);
    if (file.existsAsFile())
        loadFile (file);
    else
        fileInfo = "No se encontro el sample: " + path;
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SamplerPluginProcessor();
}
