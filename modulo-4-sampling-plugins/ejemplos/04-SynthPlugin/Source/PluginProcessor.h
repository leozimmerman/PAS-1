#pragma once

#include <JuceHeader.h>

// El 04-MidiTiming del módulo 3 convertido en plugin de instrumento.
// La estructura (procesador + editor, parámetros, estado) es la del 02-GainPlugin: ver sus comentarios.
class SynthPluginProcessor : public juce::AudioProcessor
{
public:
    SynthPluginProcessor();
    ~SynthPluginProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages) override;
    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override  { return JucePlugin_Name; }
    bool acceptsMidi() const override             { return true; }   // un instrumento recibe MIDI
    bool producesMidi() const override            { return false; }
    double getTailLengthSeconds() const override  { return 0.0; }

    int getNumPrograms() override                               { return 1; }
    int getCurrentProgram() override                            { return 0; }
    void setCurrentProgram (int) override                       {}
    const juce::String getProgramName (int) override            { return {}; }
    void changeProgramName (int, const juce::String&) override  {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState parameters;

    // ==== Teclado en pantalla ====
    // El estado del teclado (qué teclas están apretadas) vive en el procesador; el editor
    // solo lo dibuja. Así, si cerrás la ventana con una tecla apretada, el procesador no se entera
    // de nada raro, y al abrirla otra vez el teclado muestra lo que está sonando.
    juce::MidiKeyboardState keyboardState;

    // Último mensaje, para mostrarlo (el audio escribe, el editor lee)
    std::atomic<bool> lastWasNoteOn { false };
    std::atomic<int>  lastNote      { -1 };
    std::atomic<int>  lastVelocity  { 0 };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameters();

    // ==== Parámetros (los mismos de la app) ====
    std::atomic<float>* volume  = nullptr;
    std::atomic<float>* attack  = nullptr;
    std::atomic<float>* decay   = nullptr;
    std::atomic<float>* sustain = nullptr;
    std::atomic<float>* release = nullptr;

    // ==== Oscilador (igual que en la app) ====
    double sr = 44100.0;
    float phase = 0.0f;
    float frequency = 440.0f;

    // ==== Envolvente ADSR (igual que en la app) ====
    enum Stage { Idle, Attack, Decay, Sustain, Release };
    Stage stage = Idle;
    float envelope = 0.0f;
    float releaseStep = 0.0f;

    float nextEnvelopeValue();

    // ==== Voz (igual que en la app) ====
    int   currentNote = -1;
    float velocityGain = 0.0f;

    void handleMidiMessage (const juce::MidiMessage& message);
    void renderSamples (juce::AudioBuffer<float>& buffer, int startSample, int numSamples);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SynthPluginProcessor)
};
