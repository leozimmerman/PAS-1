#include "PluginProcessor.h"
#include "PluginEditor.h"

// ==== Buses (canales de entrada y de salida) ====
//
// En la app pedíamos los canales con setAudioChannels (0, 2) y abríamos la placa de audio.
// Un plugin no abre nada: el host es dueño de la placa de audio y del MIDI (por eso acá no hay
// AudioDeviceManager ni setAudioChannels). El plugin solo declara qué "buses" tiene:
//
//   pista del DAW --> [ bus de entrada ] --> processBlock --> [ bus de salida ] --> pista del DAW
//
// Acá: una entrada y una salida estéreo. Un sinte no tendría entrada; un compresor con
// sidechain tendría una segunda entrada.
GainPluginProcessor::GainPluginProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      parameters (*this, nullptr, "PARAMETERS", createParameters())
{
    gain = parameters.getRawParameterValue ("gain");
}

GainPluginProcessor::~GainPluginProcessor()
{
}

// El host pregunta: "¿podés funcionar con esta cantidad de canales?".
// Aceptamos mono o estéreo, siempre que la entrada y la salida sean iguales.
bool GainPluginProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    auto output = layouts.getMainOutputChannelSet();

    if (output != juce::AudioChannelSet::mono() && output != juce::AudioChannelSet::stereo())
        return false;

    return output == layouts.getMainInputChannelSet();
}

//==============================================================================
// ==== Parámetros ====
//
// En la app, el slider escribía directamente en un std::atomic. En un plugin el parámetro se
// declara para que el host lo conozca: así puede mostrarlo en su propia lista, automatizarlo
// (dibujar una curva que lo mueve en el tiempo), mapearlo a un controlador MIDI y guardarlo.
//
// Cada parámetro tiene:
//   - un ID ("gain"): no lo cambies después de publicar el plugin, o los proyectos viejos
//     no lo van a encontrar;
//   - un nombre para mostrar ("Gain");
//   - un rango y un valor inicial: de 0 a 1, empezando en 1 (igual que en el 03-GainPan).

juce::AudioProcessorValueTreeState::ParameterLayout GainPluginProcessor::createParameters()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "gain", 1 },
                                                             "Gain",
                                                             juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f),
                                                             1.0f));
    return layout;
}

//==============================================================================
// ==== Audio ====
//
// prepareToPlay es igual que en la app: el host avisa el sample rate y el tamaño de bloque
// antes de empezar (y otra vez si cambian).

void GainPluginProcessor::prepareToPlay (double, int)
{
}

void GainPluginProcessor::releaseResources()
{
}

// processBlock es el getNextAudioBlock de la app, con dos diferencias:
//   - El buffer ya trae el audio de la pista (la entrada): lo procesamos "en el lugar" y lo que
//     quede en el buffer es la salida. En la app no había entrada: lo llenábamos nosotros.
//   - Recibe también los mensajes MIDI del bloque (midiMessages). Este plugin no los usa.
//
// El buffer empieza en la muestra 0 y tiene getNumSamples() muestras (no hay startSample).
void GainPluginProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    float g = gain->load();

    // Ganancia: cada muestra multiplicada por g (como en el 03-GainPan del módulo 2).
    // Si movés el gain rápido se puede escuchar "zipper noise": se arregla con el suavizado del módulo 2.
    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
    {
        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            float sample = buffer.getSample (channel, i);
            buffer.setSample (channel, i, sample * g);
        }
    }
}

//==============================================================================
// ==== Editor ====
//
// El host llama a createEditor cada vez que abrís la ventana del plugin y la destruye al cerrarla.
// Por eso el editor no guarda nada importante: los parámetros y el estado viven en el procesador.

juce::AudioProcessorEditor* GainPluginProcessor::createEditor()
{
    return new GainPluginEditor (*this);
}

//==============================================================================
// ==== Estado ====
//
// Cuando guardás el proyecto del DAW, el host le pide al plugin su estado (getStateInformation)
// y lo guarda dentro del proyecto como un bloque de bytes. Al abrir el proyecto otra vez, se lo
// devuelve (setStateInformation) y el plugin queda como estaba. Lo mismo pasa con los presets
// del DAW o al duplicar la pista.
//
// El árbol de parámetros se convierte a XML y el XML a bytes:
//
//   <PARAMETERS><PARAM id="gain" value="0.5"/></PARAMETERS>

void GainPluginProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void GainPluginProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));

    // Solo si los bytes son un XML de nuestros parámetros
    if (xml != nullptr && xml->hasTagName (parameters.state.getType()))
        parameters.replaceState (juce::ValueTree::fromXml (*xml));
}

//==============================================================================
// El "main" de un plugin: el host llama a esta función para crear el procesador.
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new GainPluginProcessor();
}
