#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

// La ventana: el botón para cargar, la forma de onda, los controles de la app conectados a los
// parámetros (ver 02-GainPlugin) y el teclado en pantalla.
class SamplerPluginEditor : public juce::AudioProcessorEditor,
                            private juce::Timer
{
public:
    explicit SamplerPluginEditor (SamplerPluginProcessor& p);
    ~SamplerPluginEditor() override;

    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    SamplerPluginProcessor& pluginProcessor;

    // ==== Cargar el sample ====
    juce::TextButton loadButton { "Cargar sample..." };
    juce::Label      fileLabel;
    std::unique_ptr<juce::FileChooser> chooser;

    void chooseFile();

    // ==== Controles ====
    juce::Slider volumeSlider, rootNoteSlider, attackSlider, releaseSlider;
    juce::Label  volumeLabel   { {}, "Volumen" };
    juce::Label  rootNoteLabel { {}, "Nota raiz" };
    juce::Label  attackLabel   { {}, "Attack" };
    juce::Label  releaseLabel  { {}, "Release" };
    juce::ToggleButton interpolateButton { "Interpolacion lineal" };

    std::unique_ptr<SliderAttachment> volumeAttachment, rootNoteAttachment, attackAttachment, releaseAttachment;
    std::unique_ptr<ButtonAttachment> interpolateAttachment;  // para un sí/no: ButtonAttachment

    void setupSlider (juce::Slider& slider, juce::Label& label);

    // ==== MIDI ====
    juce::MidiKeyboardComponent keyboardComponent;
    juce::Label noteLabel;

    juce::Rectangle<int> waveformArea;

    void timerCallback() override;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SamplerPluginEditor)
};
