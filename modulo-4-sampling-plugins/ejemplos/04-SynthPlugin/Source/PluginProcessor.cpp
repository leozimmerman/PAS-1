#include "PluginProcessor.h"
#include "PluginEditor.h"

// ==== De la app al plugin ====
//
// El sinte es el mismo del 04-MidiTiming del módulo 3: seno, ADSR, una nota a la vez, y cada
// mensaje MIDI atendido en su muestra exacta. Lo que cambió:
//
//   - Es un INSTRUMENTO: no tiene bus de entrada, solo de salida (ver "Buses"), y le avisa al host
//     que quiere MIDI (acceptsMidi y, en el .jucer / CMakeLists, "Plugin is a Synth" y "MIDI Input").
//   - El MIDI lo manda el host. En la app había que habilitar los dispositivos MIDI, conectarlos al
//     deviceManager y juntar los mensajes con un MidiMessageCollector. Acá no: el host lee el teclado
//     (o el clip MIDI de la pista) y nos pasa los mensajes del bloque en el MidiBuffer de processBlock,
//     cada uno con su samplePosition. Es justo lo que el 04 necesitaba para partir el bloque en tramos.
//   - En el Standalone, el que lee el teclado MIDI de hardware es la ventana del Standalone
//     (Options -> Audio/MIDI Settings), no nuestro código.
//   - Los std::atomic de los sliders ahora son parámetros del host (ver 02-GainPlugin).

SynthPluginProcessor::SynthPluginProcessor()
    : AudioProcessor (BusesProperties()
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      parameters (*this, nullptr, "PARAMETERS", createParameters())
{
    volume  = parameters.getRawParameterValue ("volume");
    attack  = parameters.getRawParameterValue ("attack");
    decay   = parameters.getRawParameterValue ("decay");
    sustain = parameters.getRawParameterValue ("sustain");
    release = parameters.getRawParameterValue ("release");
}

SynthPluginProcessor::~SynthPluginProcessor()
{
}

// ==== Buses ====
// Un instrumento genera el sonido: no tiene entrada de audio. Aceptamos salida mono o estéreo.
bool SynthPluginProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    auto output = layouts.getMainOutputChannelSet();
    return output == juce::AudioChannelSet::mono() || output == juce::AudioChannelSet::stereo();
}

//==============================================================================
// ==== Parámetros ====
// Los mismos rangos y valores iniciales que los sliders de la app.

juce::AudioProcessorValueTreeState::ParameterLayout SynthPluginProcessor::createParameters()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    auto seconds = juce::AudioParameterFloatAttributes().withLabel ("s");

    layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "volume", 1 }, "Volumen",
                                                             juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.2f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "attack", 1 }, "Attack",
                                                             juce::NormalisableRange<float> (0.001f, 2.0f, 0.001f), 0.01f, seconds));
    layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "decay", 1 }, "Decay",
                                                             juce::NormalisableRange<float> (0.001f, 2.0f, 0.001f), 0.2f, seconds));
    layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "sustain", 1 }, "Sustain",
                                                             juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.6f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "release", 1 }, "Release",
                                                             juce::NormalisableRange<float> (0.001f, 4.0f, 0.001f), 0.3f, seconds));
    return layout;
}

//==============================================================================
// Audio

void SynthPluginProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    phase = 0.0f;
    stage = Idle;
    envelope = 0.0f;
}

void SynthPluginProcessor::releaseResources()
{
}

void SynthPluginProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    // ==== 1. Los mensajes MIDI de este bloque ====
    // Los del host ya vienen en midiMessages. Les sumamos los del teclado en pantalla
    // (el "true": agregarlos al buffer; además, las notas del host se marcan en el teclado).
    keyboardState.processNextMidiBuffer (midiMessages, 0, buffer.getNumSamples(), true);

    // ==== 2. Sintetizar, atendiendo cada mensaje en su muestra ====
    // Igual que en el 04-MidiTiming: partimos el bloque en tramos (ahí está el diagrama).
    // renderSamples escribe todas las muestras del bloque, así que no hace falta limpiarlo antes.
    int position = 0;   // hasta qué muestra del bloque ya calculamos

    for (const auto metadata : midiMessages)
    {
        int messagePosition = metadata.samplePosition;

        // El tramo desde donde íbamos hasta el mensaje...
        renderSamples (buffer, position, messagePosition - position);

        // ...el mensaje (note on / note off), justo en su muestra...
        handleMidiMessage (metadata.getMessage());

        position = messagePosition;
    }

    // ...y el último tramo, desde el último mensaje hasta el final del bloque.
    renderSamples (buffer, position, buffer.getNumSamples() - position);
}

void SynthPluginProcessor::renderSamples (juce::AudioBuffer<float>& buffer, int startSample, int numSamples)
{
    float vol = volume->load();
    float f   = frequency;   // dentro de un tramo no cambia: los mensajes están entre tramos

    for (int i = 0; i < numSamples; ++i)
    {
        // Seno (ver ejemplo 01 del módulo 3): sin (2 * pi * fase)
        float sample = std::sin (juce::MathConstants<float>::twoPi * phase);

        // La envolvente y la velocity controlan el volumen de cada muestra.
        sample = sample * nextEnvelopeValue() * velocityGain;

        int index = startSample + i;
        for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
            buffer.setSample (channel, index, sample * vol);

        phase += f / (float) sr;
        if (phase >= 1.0f)
            phase -= 1.0f;
    }
}

//==============================================================================
// ==== MIDI (igual que en la app) ====

void SynthPluginProcessor::handleMidiMessage (const juce::MidiMessage& message)
{
    if (message.isNoteOn())
    {
        currentNote = message.getNoteNumber();

        // Número de nota -> frecuencia:  f = 440 * 2^((nota - 69) / 12)
        //   https://en.wikipedia.org/wiki/MIDI_tuning_standard
        frequency = 440.0f * std::pow (2.0f, (currentNote - 69) / 12.0f);

        // Velocity -> amplitud: de 0..127 a 0..1
        velocityGain = message.getVelocity() / 127.0f;

        stage = Attack;
    }
    else if (message.isNoteOff())
    {
        if (message.getNoteNumber() == currentNote)
        {
            stage = Release;
            releaseStep = envelope / (release->load() * (float) sr);
            currentNote = -1;
        }
    }
    else
    {
        return; // otros mensajes (pedal, pitch bend, controles...) no los usamos
    }

    lastWasNoteOn = message.isNoteOn();
    lastNote      = message.getNoteNumber();
    lastVelocity  = message.getVelocity();
}

//==============================================================================
// ==== Envolvente ADSR (igual que en la app) ====

float SynthPluginProcessor::nextEnvelopeValue()
{
    float s = sustain->load();

    if (stage == Attack)
    {
        envelope += 1.0f / (attack->load() * (float) sr);
        if (envelope >= 1.0f)
        {
            envelope = 1.0f;
            stage = Decay;
        }
    }
    else if (stage == Decay)
    {
        envelope -= (1.0f - s) / (decay->load() * (float) sr);
        if (envelope <= s)
        {
            envelope = s;
            stage = Sustain;
        }
    }
    else if (stage == Sustain)
    {
        envelope = s;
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
// ==== Editor y estado: igual que en el 02-GainPlugin ====

juce::AudioProcessorEditor* SynthPluginProcessor::createEditor()
{
    return new SynthPluginEditor (*this);
}

void SynthPluginProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void SynthPluginProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));

    if (xml != nullptr && xml->hasTagName (parameters.state.getType()))
        parameters.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SynthPluginProcessor();
}
