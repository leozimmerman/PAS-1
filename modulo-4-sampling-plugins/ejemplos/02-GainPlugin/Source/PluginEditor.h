#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

// ==== El editor: la ventana del plugin ====
//
// Es un Component, como MainComponent en las apps: tiene paint y resized y se le agregan sliders.
// La diferencia es que el host lo crea y lo destruye cada vez que abrís y cerrás la ventana,
// mientras el procesador sigue sonando. Por eso el editor no guarda valores: solo muestra los
// parámetros del procesador y los cambia.
class GainPluginEditor : public juce::AudioProcessorEditor
{
public:
    explicit GainPluginEditor (GainPluginProcessor& p);
    ~GainPluginEditor() override;

    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    GainPluginProcessor& pluginProcessor;   // el procesador que creó este editor

    juce::Slider gainSlider;
    juce::Label  gainLabel { {}, "Volume" };
    juce::Label  versionLabel;              // la versión del proyecto, abajo a la derecha

    // El "attachment" conecta el slider con el parámetro, en los dos sentidos:
    // si movés el slider cambia el parámetro, y si el host lo mueve (automatización) se mueve el slider.
    // Reemplaza al onValueChange de las apps. Va declarado después del slider (se destruye antes).
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> gainAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GainPluginEditor)
};
