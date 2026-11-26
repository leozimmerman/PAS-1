#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

// La ventana: los sliders de la app conectados a los parámetros (ver 02-GainPlugin),
// el último mensaje MIDI y el teclado en pantalla.
class SynthPluginEditor : public juce::AudioProcessorEditor,
                          private juce::Timer
{
public:
    explicit SynthPluginEditor (SynthPluginProcessor& p);
    ~SynthPluginEditor() override;

    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    using Attachment = juce::AudioProcessorValueTreeState::SliderAttachment;

    SynthPluginProcessor& pluginProcessor;

    juce::Slider volumeSlider, attackSlider, decaySlider, sustainSlider, releaseSlider;
    juce::Label  volumeLabel  { {}, "Volumen" };
    juce::Label  attackLabel  { {}, "Attack" };
    juce::Label  decayLabel   { {}, "Decay" };
    juce::Label  sustainLabel { {}, "Sustain" };
    juce::Label  releaseLabel { {}, "Release" };

    std::unique_ptr<Attachment> volumeAttachment, attackAttachment, decayAttachment,
                                sustainAttachment, releaseAttachment;

    // El teclado dibuja el keyboardState del procesador (ver PluginProcessor.h)
    juce::MidiKeyboardComponent keyboardComponent;
    juce::Label midiLabel;

    void setupSlider (juce::Slider& slider, juce::Label& label);
    void timerCallback() override;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SynthPluginEditor)
};
