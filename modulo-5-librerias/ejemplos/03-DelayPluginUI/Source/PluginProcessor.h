#pragma once

#include <JuceHeader.h>

// El 05-DelayApp del módulo 2 convertido en plugin.
// La estructura (procesador + editor, parámetros, estado) es la del 02-GainPlugin: ver sus comentarios.
class DelayPluginProcessor : public juce::AudioProcessor
{
public:
    DelayPluginProcessor();
    ~DelayPluginProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages) override;
    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override  { return JucePlugin_Name; }
    bool acceptsMidi() const override             { return false; }
    bool producesMidi() const override            { return false; }

    // La "cola": cuánto sigue sonando el plugin después de que la entrada se calla.
    // Ver "Cola" en el .cpp.
    double getTailLengthSeconds() const override  { return 10.0; }

    int getNumPrograms() override                               { return 1; }
    int getCurrentProgram() override                            { return 0; }
    void setCurrentProgram (int) override                       {}
    const juce::String getProgramName (int) override            { return {}; }
    void changeProgramName (int, const juce::String&) override  {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState parameters;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameters();

    // ==== Parámetros (los mismos tres de la app) ====
    std::atomic<float>* delayTimeMs = nullptr; // tiempo de delay en milisegundos
    std::atomic<float>* feedback    = nullptr; // cuánto de la salida del delay vuelve a entrar (0 a 0.95)
    std::atomic<float>* mix         = nullptr; // dry/wet: 0 = solo señal original, 1 = solo delay

    // ==== Delay estéreo (igual que en la app) ====
    double currentSampleRate = 44100.0;

    // El buffer circular: guarda los últimos 2 segundos de audio, un canal por lado.
    juce::AudioBuffer<float> delayBuffer;
    int writePosition = 0;                     // dónde se escribe la próxima muestra

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DelayPluginProcessor)
};
