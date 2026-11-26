#pragma once

#include <JuceHeader.h>

class MainComponent : public juce::AudioAppComponent,
                      private juce::Timer
{
public:
    MainComponent();
    ~MainComponent() override;

    // Audio (se llaman desde el hilo de audio)
    void prepareToPlay (int samplesPerBlockExpected, double sampleRate) override;
    void getNextAudioBlock (const juce::AudioSourceChannelInfo& bufferToFill) override;
    void releaseResources() override;

    // Interfaz gráfica (se llaman desde el hilo de la interfaz)
    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    // ==== El sample en memoria ====
    juce::TextButton loadButton { "Cargar sample..." };
    juce::Label      fileLabel;

    juce::AudioFormatManager formatManager;      // sabe leer wav, aiff, mp3, flac...
    std::unique_ptr<juce::FileChooser> chooser;  // la ventana para elegir el archivo

    juce::AudioBuffer<float> sampleBuffer;       // todo el archivo, cargado en memoria
    double fileSampleRate = 44100.0;             // el sample rate con el que se grabó el archivo

    void chooseFile();
    void loadFile (const juce::File& file);

    // ==== Parámetros (std::atomic, ver ejemplo 02 del módulo 2) ====
    std::atomic<float> volume      { 0.5f };
    std::atomic<int>   rootNote    { 60 };    // la nota en la que el sample suena tal cual se grabó
    std::atomic<bool>  interpolate { true };  // interpolación lineal o "redondear para abajo"
    std::atomic<float> attack      { 0.005f };
    std::atomic<float> release     { 0.1f };

    juce::Slider volumeSlider, rootNoteSlider, attackSlider, releaseSlider;
    juce::Label  volumeLabel   { {}, "Volumen" };
    juce::Label  rootNoteLabel { {}, "Nota raiz" };
    juce::Label  attackLabel   { {}, "Attack" };
    juce::Label  releaseLabel  { {}, "Release" };
    juce::ToggleButton interpolateButton { "Interpolacion lineal" };

    void setupSlider (juce::Slider& slider, juce::Label& label, double min, double max,
                      std::atomic<float>& parameter, const juce::String& suffix);

    // ==== La voz (solo la usa el hilo de audio) ====
    double sr = 44100.0;         // el sample rate del dispositivo de audio
    double position = 0.0;       // dónde estamos leyendo el sample (en muestras, con decimales)
    double step = 1.0;           // cuánto avanza position en cada muestra de salida
    int    currentNote = -1;     // la nota que está sonando (-1 = ninguna)
    float  velocityGain = 0.0f;  // la velocity pasada a un número de 0 a 1

    // Envolvente de dos etapas (attack y release): evita clicks al empezar y al soltar.
    enum Stage { Idle, Attack, Sustain, Release };
    Stage stage = Idle;
    float envelope = 0.0f;
    float releaseStep = 0.0f;

    float nextEnvelopeValue();
    float readSample (int channel, double readPosition);

    // ==== MIDI (como en el ejemplo 03 del módulo 3) ====
    juce::MidiKeyboardState     keyboardState;
    juce::MidiKeyboardComponent keyboardComponent { keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard };
    juce::MidiMessageCollector  midiCollector;

    void handleMidiMessage (const juce::MidiMessage& message);

    // ==== Lo que se muestra en pantalla (el audio escribe, el timer lee) ====
    std::atomic<double> shownPosition { -1.0 };  // -1 = no está sonando
    std::atomic<int>    lastNote      { -1 };
    juce::Label noteLabel;

    juce::Rectangle<int> waveformArea;            // dónde se dibuja la forma de onda (lo calcula resized)

    void timerCallback() override;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainComponent)
};
