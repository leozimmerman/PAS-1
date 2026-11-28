#include "PluginEditor.h"

GainPluginEditor::GainPluginEditor (GainPluginProcessor& p)
    : AudioProcessorEditor (&p), pluginProcessor (p)
{
    gainSlider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    gainSlider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 20);
    addAndMakeVisible (gainSlider);

    gainLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (gainLabel);

    // ==== Versión ====
    // JucePlugin_VersionString es la versión del proyecto, la misma que ve el DAW.
    // Se cambia en Projucer: Project Settings -> Project Version (por ejemplo 1.0.0 -> 1.1.0),
    // y después Save and Open in IDE. Si compilás con CMake, en el CMakeLists.txt: project (GainPlugin VERSION 1.0.0).
    versionLabel.setText ("v" + juce::String (JucePlugin_VersionString), juce::dontSendNotification);
    versionLabel.setFont (juce::Font (juce::FontOptions (11.0f)));
    versionLabel.setColour (juce::Label::textColourId, juce::Colours::grey);
    versionLabel.setJustificationType (juce::Justification::bottomRight);
    addAndMakeVisible (versionLabel);

    // ==== Conectar el slider con el parámetro ====
    // No hace falta setRange ni setValue: el attachment toma el rango y el valor del parámetro "volume".
    gainAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        pluginProcessor.parameters, "volume", gainSlider);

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
    versionLabel.setBounds (getLocalBounds().removeFromBottom (18).reduced (4, 0));

    auto area = getLocalBounds().reduced (20);

    gainLabel.setBounds (area.removeFromTop (20));
    gainSlider.setBounds (area);
}
