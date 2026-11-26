#pragma once

#include <JuceHeader.h>

// El 01-SimpleSampler convertido en plugin de instrumento.
// La estructura (procesador + editor, parámetros, estado) es la del 02-GainPlugin: ver sus comentarios.
class SamplerPluginProcessor : public juce::AudioProcessor
{
public:
    SamplerPluginProcessor();
    ~SamplerPluginProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages) override;
    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override  { return JucePlugin_Name; }
    bool acceptsMidi() const override             { return true; }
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

    // ==== El sample (lo usa el editor) ====
    // Carga el archivo en memoria. Lo llama el editor (botón "Cargar sample...") y setStateInformation.
    void loadFile (const juce::File& file);

    juce::AudioFormatManager formatManager;      // también lo usa el FileChooser del editor
    const juce::AudioBuffer<float>& getSampleBuffer() const { return sampleBuffer; }
    double getFileSampleRate() const                     { return fileSampleRate; }
    juce::String getFileInfo() const                     { return fileInfo; }

    // ==== Teclado en pantalla (como en el 04-SynthPlugin) ====
    juce::MidiKeyboardState keyboardState;

    // ==== Lo que se muestra en pantalla (el audio escribe, el editor lee) ====
    std::atomic<double> shownPosition { -1.0 };  // -1 = no está sonando
    std::atomic<int>    lastNote      { -1 };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameters();

    // ==== El sample en memoria (igual que en la app) ====
    juce::AudioBuffer<float> sampleBuffer;       // todo el archivo, cargado en memoria
    double fileSampleRate = 44100.0;             // el sample rate con el que se grabó el archivo
    juce::String fileInfo { "Sin sample (hay algunos en PAS-1/audiofiles)" };

    // ==== Parámetros (los mismos de la app) ====
    std::atomic<float>* volume      = nullptr;
    std::atomic<float>* rootNote    = nullptr;   // los parámetros enteros y bool también se leen como float
    std::atomic<float>* interpolate = nullptr;   // 0 = apagado, 1 = prendido
    std::atomic<float>* attack      = nullptr;
    std::atomic<float>* release     = nullptr;

    // ==== La voz (igual que en la app) ====
    double sr = 44100.0;
    double position = 0.0;
    double step = 1.0;
    int    currentNote = -1;
    float  velocityGain = 0.0f;

    enum Stage { Idle, Attack, Sustain, Release };
    Stage stage = Idle;
    float envelope = 0.0f;
    float releaseStep = 0.0f;

    float nextEnvelopeValue();
    float readSample (int channel, double readPosition);
    void handleMidiMessage (const juce::MidiMessage& message);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SamplerPluginProcessor)
};
