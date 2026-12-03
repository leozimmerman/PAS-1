#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

// El editor del 03-DelayPlugin (módulo 4) con una interfaz nueva. El procesador (DSP, parámetros
// y estado) es exactamente el mismo: compará PluginProcessor.h/.cpp con los del módulo 4.
//
// Herramientas que usa (el README las explica):
//   - Paleta de colores en un solo lugar          -> Palette
//   - LookAndFeel propio (cómo se dibuja un knob) -> DelayLookAndFeel
//   - Fuente embebida con BinaryData               -> DelayLookAndFeel (constructor)
//   - Dibujo con Path y gradientes; Timer          -> EchoDisplay
//   - Layout con FlexBox y ventana redimensionable -> DelayPluginEditor

// ==== Paleta ====
// Todos los colores juntos: para cambiar el aspecto del plugin alcanza con tocar esto.
namespace Palette
{
    const juce::Colour background  { 0xff14161c };
    const juce::Colour panel       { 0xff1d2029 };
    const juce::Colour track       { 0xff2b2f3b };
    const juce::Colour accent      { 0xffff8a3d };   // naranja
    const juce::Colour accent2     { 0xffffc857 };   // amarillo (para los gradientes)
    const juce::Colour dry         { 0xff6fd3ff };   // celeste: la señal original
    const juce::Colour text        { 0xffe8e6e3 };
    const juce::Colour textDim     { 0xff8a8f9c };
}

// ==== LookAndFeel ====
// Un LookAndFeel decide CÓMO se dibujan los componentes de JUCE (sliders, botones, labels).
// Heredamos de LookAndFeel_V4 (el de siempre) y cambiamos solo lo que nos interesa.
class DelayLookAndFeel : public juce::LookAndFeel_V4
{
public:
    DelayLookAndFeel();

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider& slider) override;

    // La fuente de los labels (incluidas las cajas de texto de los knobs): la nuestra, del alto que pidan
    juce::Font getLabelFont (juce::Label& label) override;

    juce::Font titleFont (float height) const;
    juce::Font textFont (float height) const;

private:
    juce::Typeface::Ptr regular, bold;
};

// ==== Visualización del eco ====
// Dibuja las repeticiones que produce el delay: la señal original (dry) y los ecos, cada uno
// "tiempo" después del anterior y multiplicado por "feedback": lo que haría el delay con un solo golpe.
// Lee los parámetros del procesador y se redibuja con un Timer, así que sigue a los knobs y a la automatización.
class EchoDisplay : public juce::Component,
                    private juce::Timer
{
public:
    EchoDisplay (juce::AudioProcessorValueTreeState& parameters, DelayLookAndFeel& lookAndFeel);

    void paint (juce::Graphics& g) override;

private:
    std::atomic<float>* time     = nullptr;
    std::atomic<float>* feedback = nullptr;
    std::atomic<float>* mix      = nullptr;
    DelayLookAndFeel& laf;

    void timerCallback() override { repaint(); }
};

// ==== El editor ====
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

    // Va primero: tiene que existir antes que los componentes que lo usan y destruirse después.
    DelayLookAndFeel lookAndFeel;

    EchoDisplay echoDisplay;

    juce::Slider timeSlider, feedbackSlider, mixSlider;
    juce::Label  timeLabel     { {}, "TIEMPO" };
    juce::Label  feedbackLabel { {}, "FEEDBACK" };
    juce::Label  mixLabel      { {}, "DRY / WET" };

    std::unique_ptr<Attachment> timeAttachment, feedbackAttachment, mixAttachment;

    juce::Rectangle<int> headerArea;

    void setupKnob (juce::Slider& slider, juce::Label& label);

    // Tamaño de diseño: todo se calcula como proporción de esto, así la ventana se puede agrandar.
    static constexpr int designWidth  = 640;
    static constexpr int designHeight = 400;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DelayPluginEditor)
};
