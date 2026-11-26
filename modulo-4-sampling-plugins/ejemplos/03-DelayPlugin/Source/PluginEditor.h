#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

// La ventana: los tres sliders de la app, conectados a los parámetros con attachments (ver 02-GainPlugin).
class DelayPluginEditor : public juce::AudioProcessorEditor
{
public:
    explicit DelayPluginEditor (DelayPluginProcessor& p);
    ~DelayPluginEditor() override;

    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    using Attachment = juce::AudioProcessorValueTreeState::SliderAttachment;

    DelayPluginProcessor& pluginProcessor;

    juce::Slider timeSlider;
    juce::Label  timeLabel     { {}, "Tiempo (ms)" };
    juce::Slider feedbackSlider;
    juce::Label  feedbackLabel { {}, "Feedback" };
    juce::Slider mixSlider;
    juce::Label  mixLabel      { {}, "Dry/Wet" };

    // Después de los sliders (se destruyen antes)
    std::unique_ptr<Attachment> timeAttachment, feedbackAttachment, mixAttachment;

    void setupSlider (juce::Slider& slider, juce::Label& label);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DelayPluginEditor)
};
