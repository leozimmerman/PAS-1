#include "PluginEditor.h"

DelayPluginEditor::DelayPluginEditor (DelayPluginProcessor& p)
    : AudioProcessorEditor (&p), pluginProcessor (p)
{
    setupSlider (timeSlider,     timeLabel);
    setupSlider (feedbackSlider, feedbackLabel);
    setupSlider (mixSlider,      mixLabel);

    // ==== Conectar los sliders con los parámetros ====
    // En la app cada slider tenía setRange, setValue y onValueChange; acá lo hace el attachment.
    timeAttachment     = std::make_unique<Attachment> (pluginProcessor.parameters, "time",     timeSlider);
    feedbackAttachment = std::make_unique<Attachment> (pluginProcessor.parameters, "feedback", feedbackSlider);
    mixAttachment      = std::make_unique<Attachment> (pluginProcessor.parameters, "mix",      mixSlider);

    setSize (500, 170);
}

DelayPluginEditor::~DelayPluginEditor()
{
}

void DelayPluginEditor::setupSlider (juce::Slider& slider, juce::Label& label)
{
    slider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 60, 20);
    addAndMakeVisible (slider);
    addAndMakeVisible (label);
}

void DelayPluginEditor::paint (juce::Graphics& g)
{
    g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));
}

void DelayPluginEditor::resized()
{
    auto area = getLocalBounds().reduced (20);

    juce::Slider* sliders[] = { &timeSlider, &feedbackSlider, &mixSlider };
    juce::Label*  labels[]  = { &timeLabel,  &feedbackLabel,  &mixLabel };
    for (int i = 0; i < 3; ++i)
    {
        auto row = area.removeFromTop (30);
        labels[i]->setBounds (row.removeFromLeft (100));
        sliders[i]->setBounds (row);
        area.removeFromTop (10);
    }
}
