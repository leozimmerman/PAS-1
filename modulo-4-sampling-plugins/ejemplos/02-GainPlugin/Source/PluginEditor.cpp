#include "PluginEditor.h"

GainPluginEditor::GainPluginEditor (GainPluginProcessor& p)
    : AudioProcessorEditor (&p), pluginProcessor (p)
{
    gainSlider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    gainSlider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 20);
    addAndMakeVisible (gainSlider);

    gainLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (gainLabel);

    // ==== Conectar el slider con el parámetro ====
    // No hace falta setRange ni setValue: el attachment toma el rango y el valor del parámetro "gain".
    gainAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        pluginProcessor.parameters, "gain", gainSlider);

    setSize (200, 220);
}

GainPluginEditor::~GainPluginEditor()
{
}

void GainPluginEditor::paint (juce::Graphics& g)
{
    g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));
}

void GainPluginEditor::resized()
{
    auto area = getLocalBounds().reduced (20);

    gainLabel.setBounds (area.removeFromTop (20));
    gainSlider.setBounds (area);
}
