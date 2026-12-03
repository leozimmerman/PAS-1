#include "PluginProcessor.h"
#include "PluginEditor.h"

// ==== De la app al plugin ====
//
// El algoritmo es el mismo del 05-DelayApp del módulo 2, línea por línea. Lo que cambió:
//
//   - No hay reproductor de archivos. En la app, el delay necesitaba una señal y la sacábamos
//     de un archivo (Cargar, Play, Stop). Un efecto recibe el audio de la pista del DAW:
//     processBlock ya trae la entrada en el buffer. Por eso desaparecen loadButton, transport, etc.
//   - Los tres std::atomic de la app ahora son parámetros del host (ver 02-GainPlugin):
//     se pueden automatizar (por ejemplo, subir el feedback al final de una frase) y se guardan
//     con el proyecto.
//   - getNextAudioBlock pasa a ser processBlock: el buffer empieza en la muestra 0 (no hay startSample).

DelayPluginProcessor::DelayPluginProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      parameters (*this, nullptr, "PARAMETERS", createParameters())
{
    delayTimeMs = parameters.getRawParameterValue ("time");
    feedback    = parameters.getRawParameterValue ("feedback");
    mix         = parameters.getRawParameterValue ("mix");
}

DelayPluginProcessor::~DelayPluginProcessor()
{
}

// Mono o estéreo, con la entrada igual a la salida (como en el 02).
bool DelayPluginProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    auto output = layouts.getMainOutputChannelSet();

    if (output != juce::AudioChannelSet::mono() && output != juce::AudioChannelSet::stereo())
        return false;

    return output == layouts.getMainInputChannelSet();
}

//==============================================================================
// ==== Parámetros ====
// Los mismos rangos y valores iniciales que los sliders de la app.

juce::AudioProcessorValueTreeState::ParameterLayout DelayPluginProcessor::createParameters()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "time", 1 }, "Tiempo",
                                                             juce::NormalisableRange<float> (1.0f, 2000.0f, 1.0f), 400.0f,
                                                             juce::AudioParameterFloatAttributes().withLabel ("ms")));

    // Menos de 1: si no, el eco nunca se apaga
    layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "feedback", 1 }, "Feedback",
                                                             juce::NormalisableRange<float> (0.0f, 0.95f, 0.01f), 0.4f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "mix", 1 }, "Dry/Wet",
                                                             juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.5f));
    return layout;
}

//==============================================================================
// ==== Reservar el buffer circular ====
//
// Igual que en la app: se reserva acá y no en processBlock, porque en el hilo de audio no se pide memoria.
// En un plugin esto importa más: el host puede llamar a prepareToPlay varias veces (al cambiar el
// sample rate del proyecto, al activar y desactivar el plugin...). Cada vez, el buffer se rehace
// con el tamaño justo para 2 segundos al sample rate nuevo.

void DelayPluginProcessor::prepareToPlay (double sampleRate, int)
{
    currentSampleRate = sampleRate;
    int maxDelaySamples = (int) (2.0 * sampleRate);  // 2 segundos
    delayBuffer.setSize (2, maxDelaySamples);        // 2 canales
    delayBuffer.clear();                             // todo en silencio
    writePosition = 0;
}

void DelayPluginProcessor::releaseResources()
{
}

//==============================================================================
// ==== Delay con buffer circular ====
//
// Es el mismo código del 05-DelayApp: ahí están los diagramas del buffer circular y del feedback.
//
//   entrada ──┬──────────────────────────────────────── x (1 - wet) ──┐
//             │                                                       (+)──> salida
//             └──>(+)──> [ buffer circular: retardo ] ──┬─ x wet ─────┘
//                  ^                                    │
//                  └──────────── x feedback <───────────┘
//
// La única diferencia: "entrada" ahora es el audio de la pista, que ya viene en el buffer.

void DelayPluginProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    int numChannels = juce::jmin (buffer.getNumChannels(), 2);
    int delayBufferSize = delayBuffer.getNumSamples();

    // De milisegundos a muestras: a 44100 Hz, 1000 ms son 44100 muestras
    int delaySamples = (int) (delayTimeMs->load() / 1000.0f * (float) currentSampleRate);
    delaySamples = juce::jlimit (1, delayBufferSize - 1, delaySamples);

    float fb = feedback->load();
    float wet = mix->load();

    // Afuera las muestras, adentro los canales: writePosition es una sola para los dos canales.
    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        // Posición de lectura: delaySamples muestras antes de la de escritura
        int readPosition = writePosition - delaySamples;
        if (readPosition < 0)
            readPosition += delayBufferSize;  // dar la vuelta

        for (int channel = 0; channel < numChannels; ++channel)
        {
            float input   = buffer.getSample (channel, i);
            float delayed = delayBuffer.getSample (channel, readPosition);

            // Guardar la entrada más una parte del eco (feedback): así se repite varias veces
            delayBuffer.setSample (channel, writePosition, input + delayed * fb);

            // Salida: mezcla de la señal original (dry) y el eco (wet)
            float output = input * (1.0f - wet) + delayed * wet;
            buffer.setSample (channel, i, output);
        }

        // Avanzar la posición de escritura, y volver a 0 al llegar al final
        writePosition = writePosition + 1;
        if (writePosition == delayBufferSize)
            writePosition = 0;
    }
}

//==============================================================================
// ==== Cola ====
//
// Cuando la pista se calla, el eco sigue sonando un rato. Algunos DAW dejan de llamar a
// processBlock cuando no hay audio en la pista (o al exportar, cortan apenas termina el último clip):
// getTailLengthSeconds les avisa cuánto tiempo más tienen que seguir. Con feedback 0.95 y 2 s
// de tiempo, el eco tarda mucho en apagarse del todo; 10 s es un valor razonable.

//==============================================================================
// ==== Editor y estado: igual que en el 02-GainPlugin ====

juce::AudioProcessorEditor* DelayPluginProcessor::createEditor()
{
    return new DelayPluginEditor (*this);
}

void DelayPluginProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void DelayPluginProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));

    if (xml != nullptr && xml->hasTagName (parameters.state.getType()))
        parameters.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new DelayPluginProcessor();
}
