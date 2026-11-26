#include "PluginEditor.h"

SynthPluginEditor::SynthPluginEditor (SynthPluginProcessor& p)
    : AudioProcessorEditor (&p),
      pluginProcessor (p),
      keyboardComponent (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    setupSlider (volumeSlider,  volumeLabel);
    setupSlider (attackSlider,  attackLabel);
    setupSlider (decaySlider,   decayLabel);
    setupSlider (sustainSlider, sustainLabel);
    setupSlider (releaseSlider, releaseLabel);

    auto& params = pluginProcessor.parameters;
    volumeAttachment  = std::make_unique<Attachment> (params, "volume",  volumeSlider);
    attackAttachment  = std::make_unique<Attachment> (params, "attack",  attackSlider);
    decayAttachment   = std::make_unique<Attachment> (params, "decay",   decaySlider);
    sustainAttachment = std::make_unique<Attachment> (params, "sustain", sustainSlider);
    releaseAttachment = std::make_unique<Attachment> (params, "release", releaseSlider);

    // ==== Teclado en pantalla ====
    // Sirve para tocar el plugin sin teclado MIDI (en el Standalone o en el AudioPluginHost).
    // Dentro de un DAW, las teclas A S D F suelen estar tomadas por el DAW: usá el mouse.
    addAndMakeVisible (keyboardComponent);
    addAndMakeVisible (midiLabel);
    midiLabel.setText ("Teclado: clic con el mouse o teclas A S D F...", juce::dontSendNotification);

    setSize (700, 380);
    startTimerHz (30);
}

SynthPluginEditor::~SynthPluginEditor()
{
}

void SynthPluginEditor::setupSlider (juce::Slider& slider, juce::Label& label)
{
    slider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 80, 20);
    addAndMakeVisible (slider);
    addAndMakeVisible (label);
}

// Igual que el timerCallback de la app: lee los atomic que escribe el hilo de audio.
void SynthPluginEditor::timerCallback()
{
    int note = pluginProcessor.lastNote;
    if (note < 0)
        return; // todavía no llegó ninguna nota

    midiLabel.setText (juce::String (pluginProcessor.lastWasNoteOn ? "Note on " : "Note off")
                           + "   nota " + juce::String (note)
                           + " (" + juce::MidiMessage::getMidiNoteName (note, true, true, 3) + ")"
                           + "   velocity " + juce::String (pluginProcessor.lastVelocity.load()),
                       juce::dontSendNotification);
}

void SynthPluginEditor::paint (juce::Graphics& g)
{
    g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));
}

void SynthPluginEditor::resized()
{
    auto area = getLocalBounds().reduced (20);

    juce::Slider* sliders[] = { &volumeSlider, &attackSlider, &decaySlider, &sustainSlider, &releaseSlider };
    juce::Label*  labels[]  = { &volumeLabel,  &attackLabel,  &decayLabel,  &sustainLabel,  &releaseLabel };
    for (int i = 0; i < 5; ++i)
    {
        auto row = area.removeFromTop (30);
        labels[i]->setBounds (row.removeFromLeft (100));
        sliders[i]->setBounds (row);
        area.removeFromTop (5);
    }
    area.removeFromTop (10);

    midiLabel.setBounds (area.removeFromTop (25));
    area.removeFromTop (5);
    keyboardComponent.setBounds (area.removeFromTop (100));
}
