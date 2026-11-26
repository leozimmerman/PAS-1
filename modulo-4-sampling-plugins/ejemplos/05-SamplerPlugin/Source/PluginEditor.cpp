#include "PluginEditor.h"

SamplerPluginEditor::SamplerPluginEditor (SamplerPluginProcessor& p)
    : AudioProcessorEditor (&p),
      pluginProcessor (p),
      keyboardComponent (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    // ---- Cargar el sample ----
    addAndMakeVisible (loadButton);
    addAndMakeVisible (fileLabel);
    loadButton.onClick = [this] { chooseFile(); };

    // ---- Controles ----
    setupSlider (volumeSlider,   volumeLabel);
    setupSlider (rootNoteSlider, rootNoteLabel);
    setupSlider (attackSlider,   attackLabel);
    setupSlider (releaseSlider,  releaseLabel);
    addAndMakeVisible (interpolateButton);

    auto& params = pluginProcessor.parameters;
    volumeAttachment      = std::make_unique<SliderAttachment> (params, "volume",      volumeSlider);
    rootNoteAttachment    = std::make_unique<SliderAttachment> (params, "rootNote",    rootNoteSlider);
    attackAttachment      = std::make_unique<SliderAttachment> (params, "attack",      attackSlider);
    releaseAttachment     = std::make_unique<SliderAttachment> (params, "release",     releaseSlider);
    interpolateAttachment = std::make_unique<ButtonAttachment> (params, "interpolate", interpolateButton);

    // ---- MIDI ----
    addAndMakeVisible (keyboardComponent);
    addAndMakeVisible (noteLabel);
    keyboardComponent.setLowestVisibleKey (36);

    setSize (700, 560);
    startTimerHz (30);
}

SamplerPluginEditor::~SamplerPluginEditor()
{
}

void SamplerPluginEditor::setupSlider (juce::Slider& slider, juce::Label& label)
{
    slider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 80, 20);
    addAndMakeVisible (slider);
    addAndMakeVisible (label);
}

//==============================================================================
// ==== Elegir el archivo ====
// La ventana para elegir es del editor (es interfaz), pero la carga la hace el procesador.

void SamplerPluginEditor::chooseFile()
{
    chooser = std::make_unique<juce::FileChooser> ("Elegir un sample", juce::File(),
                                                   pluginProcessor.formatManager.getWildcardForAllFormats());

    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [this] (const juce::FileChooser& fc)
                          {
                              if (fc.getResult().existsAsFile())
                                  pluginProcessor.loadFile (fc.getResult());
                          });
}

//==============================================================================
// ==== Lo que se muestra ====
// Como en la app, un Timer lee los atomic que escribe el hilo de audio. La diferencia es que ahora
// están en el procesador. El nombre del archivo también se lee del procesador: si el sample se
// cargó con la ventana cerrada (al abrir el proyecto), el editor igual lo muestra.

void SamplerPluginEditor::timerCallback()
{
    fileLabel.setText (pluginProcessor.getFileInfo(), juce::dontSendNotification);
    repaint (waveformArea);

    int note = pluginProcessor.lastNote;
    if (note < 0)
    {
        noteLabel.setText ("Teclado: clic con el mouse o teclas A S D F...", juce::dontSendNotification);
        return;
    }

    // Las mismas cuentas que handleMidiMessage, para mostrarlas.
    // getSampleRate() es el sample rate que el host le dio al plugin (en la app, el de la placa).
    int    root      = (int) pluginProcessor.parameters.getRawParameterValue ("rootNote")->load();
    double ratio     = std::pow (2.0, (note - root) / 12.0);
    double fileSr    = pluginProcessor.getFileSampleRate();
    double hostSr    = pluginProcessor.getSampleRate();
    double shownStep = hostSr > 0.0 ? ratio * fileSr / hostSr : 0.0;

    noteLabel.setText ("Nota " + juce::String (note)
                           + "   ratio " + juce::String (ratio, 3)
                           + "   paso = " + juce::String (ratio, 3)
                           + " x " + juce::String (fileSr, 0)
                           + " / " + juce::String (hostSr, 0)
                           + " = " + juce::String (shownStep, 3),
                       juce::dontSendNotification);
}

void SamplerPluginEditor::paint (juce::Graphics& g)
{
    g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));

    // ==== Dibujar el sample (igual que en la app) ====
    g.setColour (juce::Colours::black);
    g.fillRect (waveformArea);

    const auto& sampleBuffer = pluginProcessor.getSampleBuffer();
    int numSamples = sampleBuffer.getNumSamples();
    if (numSamples == 0)
        return;

    int   width  = waveformArea.getWidth();
    float top    = (float) waveformArea.getY();
    float height = (float) waveformArea.getHeight();

    g.setColour (juce::Colours::lightgreen);
    for (int x = 0; x < width; ++x)
    {
        int start = (int) ((juce::int64) numSamples * x / width);
        int end   = (int) ((juce::int64) numSamples * (x + 1) / width);
        auto range = sampleBuffer.findMinMax (0, start, juce::jmax (1, end - start));

        float yMax = top + height * (1.0f - range.getEnd())   / 2.0f;
        float yMin = top + height * (1.0f - range.getStart()) / 2.0f;
        g.drawVerticalLine (waveformArea.getX() + x, yMax, yMin);
    }

    // Línea de la posición de lectura
    double pos = pluginProcessor.shownPosition;
    if (pos >= 0.0)
    {
        float x = (float) waveformArea.getX() + (float) (pos / numSamples) * (float) width;
        g.setColour (juce::Colours::red);
        g.drawVerticalLine ((int) x, top, top + height);
    }
}

void SamplerPluginEditor::resized()
{
    auto area = getLocalBounds().reduced (20);

    auto fileRow = area.removeFromTop (30);
    loadButton.setBounds (fileRow.removeFromLeft (140));
    fileRow.removeFromLeft (10);
    fileLabel.setBounds (fileRow);
    area.removeFromTop (10);

    waveformArea = area.removeFromTop (120);
    area.removeFromTop (10);

    juce::Slider* sliders[] = { &volumeSlider, &rootNoteSlider, &attackSlider, &releaseSlider };
    juce::Label*  labels[]  = { &volumeLabel,  &rootNoteLabel,  &attackLabel,  &releaseLabel };
    for (int i = 0; i < 4; ++i)
    {
        auto row = area.removeFromTop (30);
        labels[i]->setBounds (row.removeFromLeft (100));
        sliders[i]->setBounds (row);
        area.removeFromTop (5);
    }

    interpolateButton.setBounds (area.removeFromTop (30).removeFromLeft (250));
    area.removeFromTop (10);

    noteLabel.setBounds (area.removeFromTop (25));
    area.removeFromTop (5);
    keyboardComponent.setBounds (area.removeFromTop (100));
}
