#pragma once

#include <JuceHeader.h>

// ==== El procesador: la parte del plugin que hace el audio ====
//
// En las apps de los módulos 2 y 3 había un solo objeto, MainComponent, que era a la vez
// la ventana y la fuente de audio. Un plugin se parte en dos clases:
//
//   GainPluginProcessor (este archivo)  -> el audio, los parámetros y el estado. Vive todo el
//                                          tiempo que el plugin esté cargado en el DAW.
//   GainPluginEditor (PluginEditor.h)   -> la ventana. El DAW la crea al abrirla y la destruye
//                                          al cerrarla, aunque el plugin siga sonando.
//
// Tampoco hay Main.cpp: no somos un programa, somos una pieza que carga otro programa (el "host":
// Ableton, Reaper, Logic, el AudioPluginHost de JUCE...). El host llama a createPluginFilter()
// (al final de PluginProcessor.cpp) para crear el procesador.
class GainPluginProcessor : public juce::AudioProcessor
{
public:
    GainPluginProcessor();
    ~GainPluginProcessor() override;

    // Audio (las llama el host desde el hilo de audio)
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages) override;
    void releaseResources() override;

    // Qué combinaciones de canales aceptamos (ver "Buses" en el .cpp)
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    // La ventana
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    // Datos que el host le pregunta al plugin
    const juce::String getName() const override  { return JucePlugin_Name; }
    bool acceptsMidi() const override             { return false; }
    bool producesMidi() const override            { return false; }
    double getTailLengthSeconds() const override  { return 0.0; } // un delay devolvería cuánto dura su cola

    // "Programas" (presets internos): no los usamos, pero el host los pide.
    int getNumPrograms() override                               { return 1; }
    int getCurrentProgram() override                            { return 0; }
    void setCurrentProgram (int) override                       {}
    const juce::String getProgramName (int) override            { return {}; }
    void changeProgramName (int, const juce::String&) override  {}

    // Estado: el host lo guarda dentro del proyecto del DAW (ver "Estado" en el .cpp)
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // ==== Parámetros ====
    // El "árbol de parámetros": guarda los parámetros que ve el host y el editor se conecta a él.
    // Es público para que el editor pueda usarlo.
    juce::AudioProcessorValueTreeState parameters;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameters();

    // El valor actual del parámetro "volume". getRawParameterValue devuelve un std::atomic<float>
    // (ver ejemplo 02 del módulo 2): el host y el editor lo escriben, el hilo de audio lo lee.
    std::atomic<float>* gain = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GainPluginProcessor)
};
