#include "PluginEditor.h"
#include "BinaryData.h"   // la fuente embebida (ver "Fuente embebida")

//==============================================================================
// ==== LookAndFeel ====

DelayLookAndFeel::DelayLookAndFeel()
{
    // ==== Fuente embebida (BinaryData) ====
    // Los .ttf de Resources/ quedan dentro del plugin como arreglos de bytes: BinaryData::<nombre>
    // (CMake: juce_add_binary_data; Projucer: archivos marcados como "Binary Resource").
    // Así el plugin se ve igual en cualquier computadora, tenga o no la fuente instalada.
    regular = juce::Typeface::createSystemTypefaceFor (BinaryData::SpaceMonoRegular_ttf,
                                                       (size_t) BinaryData::SpaceMonoRegular_ttfSize);
    bold    = juce::Typeface::createSystemTypefaceFor (BinaryData::SpaceMonoBold_ttf,
                                                       (size_t) BinaryData::SpaceMonoBold_ttfSize);

    // La fuente por defecto de todo lo que dibuje este LookAndFeel (labels, cajas de texto)
    setDefaultSansSerifTypeface (regular);

    // Colores de los componentes estándar, tomados de la paleta
    setColour (juce::Label::textColourId,                 Palette::text);
    setColour (juce::Slider::textBoxTextColourId,         Palette::text);
    setColour (juce::Slider::textBoxOutlineColourId,      juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId,   juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxHighlightColourId,    Palette::accent.withAlpha (0.4f));
    setColour (juce::TextEditor::textColourId,            Palette::text);
    setColour (juce::CaretComponent::caretColourId,       Palette::accent);
}

juce::Font DelayLookAndFeel::getLabelFont (juce::Label& label)
{
    // La caja de texto de un knob es un Label dentro del Slider: que la letra siga su alto
    if (dynamic_cast<juce::Slider*> (label.getParentComponent()) != nullptr)
        return textFont ((float) label.getHeight() * 0.75f);

    return textFont (label.getFont().getHeight());
}

juce::Font DelayLookAndFeel::titleFont (float height) const
{
    return juce::Font (juce::FontOptions (bold).withHeight (height));
}

juce::Font DelayLookAndFeel::textFont (float height) const
{
    return juce::Font (juce::FontOptions (regular).withHeight (height));
}

// Cómo se dibuja un slider rotativo (un "knob"):
//
//          valor
//        .-'''-.        arco de fondo: todo el recorrido posible
//      /   |   \       arco de valor: desde el principio hasta el valor actual, con gradiente
//     |    o    |      cuerpo: un círculo, con un punto que marca el valor
//      \       /
//       '     '
//    inicio   fin
//
// JUCE nos da el rectángulo, la posición del slider (de 0 a 1) y los ángulos de inicio y fin.
void DelayLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                         float sliderPos, float startAngle, float endAngle, juce::Slider&)
{
    auto bounds  = juce::Rectangle<int> (x, y, width, height).toFloat().reduced (4.0f);
    auto size    = juce::jmin (bounds.getWidth(), bounds.getHeight());
    auto centre  = bounds.getCentre();
    auto radius  = size / 2.0f;
    auto arcWidth = radius * 0.14f;
    auto arcRadius = radius - arcWidth / 2.0f;
    auto valueAngle = startAngle + sliderPos * (endAngle - startAngle);

    // Arco de fondo
    juce::Path track;
    track.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f, startAngle, endAngle, true);
    g.setColour (Palette::track);
    g.strokePath (track, juce::PathStrokeType (arcWidth, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Arco de valor, con un gradiente de un color a otro
    juce::Path value;
    value.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f, startAngle, valueAngle, true);
    juce::ColourGradient gradient (Palette::accent, bounds.getBottomLeft(),
                                   Palette::accent2, bounds.getTopRight(), false);
    g.setGradientFill (gradient);
    g.strokePath (value, juce::PathStrokeType (arcWidth, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Cuerpo
    auto bodyRadius = radius * 0.68f;
    auto body = juce::Rectangle<float> (bodyRadius * 2.0f, bodyRadius * 2.0f).withCentre (centre);
    g.setGradientFill (juce::ColourGradient (Palette::panel.brighter (0.25f), body.getTopLeft(),
                                             Palette::panel.darker (0.3f), body.getBottomRight(), false));
    g.fillEllipse (body);

    // Punto indicador (en el ángulo del valor; el ángulo 0 está arriba)
    auto dotDistance = bodyRadius * 0.7f;
    auto dot = centre.getPointOnCircumference (dotDistance, valueAngle);
    auto dotSize = radius * 0.14f;
    g.setColour (Palette::accent2);
    g.fillEllipse (juce::Rectangle<float> (dotSize, dotSize).withCentre (dot));
}

//==============================================================================
// ==== Visualización del eco ====

EchoDisplay::EchoDisplay (juce::AudioProcessorValueTreeState& parameters, DelayLookAndFeel& lookAndFeel)
    : laf (lookAndFeel)
{
    time     = parameters.getRawParameterValue ("time");
    feedback = parameters.getRawParameterValue ("feedback");
    mix      = parameters.getRawParameterValue ("mix");

    // Redibujar 30 veces por segundo: así el dibujo sigue a los parámetros aunque los mueva el DAW
    // (automatización), no solo cuando tocás un knob.
    startTimerHz (30);
}

void EchoDisplay::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    auto scale  = bounds.getHeight() / 200.0f;   // para que los tamaños crezcan con la ventana

    g.setColour (Palette::panel);
    g.fillRoundedRectangle (bounds, 12.0f * scale);

    auto plot = bounds.reduced (20.0f * scale, 18.0f * scale);
    auto baseline = plot.getBottom();

    float timeSec = time->load() / 1000.0f;
    float fb      = feedback->load();
    float wet     = mix->load();

    // Cuánto tiempo entra en el dibujo: unas 8 repeticiones, entre 0,25 y 6 segundos.
    float window = juce::jlimit (0.25f, 6.0f, timeSec * 8.0f);

    auto xForTime = [&] (float seconds) { return plot.getX() + plot.getWidth() * seconds / window; };

    // ==== La curva que une los ecos (Path) ====
    // Los ecos decaen como fb, fb², fb³...: el Path pasa por la punta de cada uno
    // y lo rellenamos con un gradiente que se desvanece hacia abajo.
    juce::Path envelope;
    envelope.startNewSubPath (xForTime (timeSec), baseline);

    float amplitude = wet;
    int maxEchoes = 200;
    for (int k = 1; k <= maxEchoes; ++k)
    {
        float t = timeSec * (float) k;
        if (t > window || amplitude < 0.005f)
            break;

        envelope.lineTo (xForTime (t), baseline - plot.getHeight() * amplitude);
        amplitude *= fb;
    }

    auto lastPoint = envelope.getCurrentPosition();
    envelope.lineTo (lastPoint.x, baseline);
    envelope.closeSubPath();

    g.setGradientFill (juce::ColourGradient (Palette::accent.withAlpha (0.35f), 0.0f, plot.getY(),
                                             Palette::accent.withAlpha (0.0f), 0.0f, baseline, false));
    g.fillPath (envelope);

    // ==== Los impulsos ====
    auto drawImpulse = [&] (float t, float height, juce::Colour colour)
    {
        float x = xForTime (t);
        float top = baseline - plot.getHeight() * height;

        g.setColour (colour);
        g.drawLine (x, baseline, x, top, 2.5f * scale);
        g.fillEllipse (juce::Rectangle<float> (7.0f * scale, 7.0f * scale).withCentre ({ x, top }));
    };

    drawImpulse (0.0f, 1.0f - wet, Palette::dry);   // la señal original

    amplitude = wet;
    for (int k = 1; k <= maxEchoes; ++k)
    {
        float t = timeSec * (float) k;
        if (t > window || amplitude < 0.005f)
            break;

        drawImpulse (t, amplitude, Palette::accent);
        amplitude *= fb;
    }

    // Línea de base
    g.setColour (Palette::track);
    g.drawLine (plot.getX(), baseline, plot.getRight(), baseline, 1.5f * scale);

    // Escala de tiempo
    g.setColour (Palette::textDim);
    g.setFont (laf.textFont (11.0f * scale));
    g.drawText (juce::String (juce::roundToInt (window * 1000.0f)) + " ms",
                plot.withTrimmedTop (plot.getHeight() - 14.0f * scale).translated (0.0f, 14.0f * scale),
                juce::Justification::centredRight);
}

//==============================================================================
// ==== El editor ====

DelayPluginEditor::DelayPluginEditor (DelayPluginProcessor& p)
    : AudioProcessorEditor (&p),
      pluginProcessor (p),
      echoDisplay (p.parameters, lookAndFeel)
{
    // Todo lo que esté adentro del editor usa nuestro LookAndFeel
    setLookAndFeel (&lookAndFeel);

    addAndMakeVisible (echoDisplay);

    setupKnob (timeSlider,     timeLabel);
    setupKnob (feedbackSlider, feedbackLabel);
    setupKnob (mixSlider,      mixLabel);

    timeAttachment     = std::make_unique<Attachment> (pluginProcessor.parameters, "time",     timeSlider);
    feedbackAttachment = std::make_unique<Attachment> (pluginProcessor.parameters, "feedback", feedbackSlider);
    mixAttachment      = std::make_unique<Attachment> (pluginProcessor.parameters, "mix",      mixSlider);
    timeSlider.setTextValueSuffix (" ms");

    // ==== Ventana redimensionable, con proporción fija ====
    // setResizable: el host deja cambiar el tamaño (y JUCE agrega una esquina para arrastrar).
    // El "constrainer" limita el tamaño y mantiene la proporción ancho/alto del diseño.
    setResizable (true, true);
    setResizeLimits (designWidth / 2, designHeight / 2, designWidth * 2, designHeight * 2);
    getConstrainer()->setFixedAspectRatio ((double) designWidth / (double) designHeight);
    setSize (designWidth, designHeight);
}

DelayPluginEditor::~DelayPluginEditor()
{
    // Antes de que se destruya el LookAndFeel, que los componentes dejen de usarlo
    setLookAndFeel (nullptr);
}

void DelayPluginEditor::setupKnob (juce::Slider& slider, juce::Label& label)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 90, 22);
    addAndMakeVisible (slider);

    label.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (label);
}

void DelayPluginEditor::paint (juce::Graphics& g)
{
    // Fondo con un gradiente vertical suave
    g.setGradientFill (juce::ColourGradient (Palette::background.brighter (0.08f), 0.0f, 0.0f,
                                             Palette::background, 0.0f, (float) getHeight(), false));
    g.fillAll();

    // Título
    auto scale = (float) getHeight() / (float) designHeight;
    g.setColour (Palette::text);
    g.setFont (lookAndFeel.titleFont (26.0f * scale));
    g.drawText ("DELAY", headerArea, juce::Justification::centredLeft);

    g.setColour (Palette::textDim);
    g.setFont (lookAndFeel.textFont (12.0f * scale));
    g.drawText ("PAS 1 / modulo 5", headerArea, juce::Justification::centredRight);
}

void DelayPluginEditor::resized()
{
    // Todos los tamaños se multiplican por scale: al agrandar la ventana, crece todo junto.
    auto scale = (float) getHeight() / (float) designHeight;
    auto px = [scale] (float value) { return juce::roundToInt (value * scale); };

    auto area = getLocalBounds().reduced (px (20));

    headerArea = area.removeFromTop (px (36));
    area.removeFromTop (px (10));

    echoDisplay.setBounds (area.removeFromTop (px (170)));
    area.removeFromTop (px (12));

    // Las cajas de texto de los knobs también escalan
    for (auto* slider : { &timeSlider, &feedbackSlider, &mixSlider })
        slider->setTextBoxStyle (juce::Slider::TextBoxBelow, false, px (90), px (22));

    for (auto* label : { &timeLabel, &feedbackLabel, &mixLabel })
        label->setFont (lookAndFeel.textFont (12.0f * scale));

    // ==== Layout con FlexBox ====
    // En vez de ir recortando con removeFromLeft, le decimos a FlexBox qué columnas hay y cómo
    // repartir el espacio: tres columnas iguales (flex 1), centradas. Si agregás un cuarto knob,
    // alcanza con sumarlo a la lista.
    juce::Slider* sliders[] = { &timeSlider, &feedbackSlider, &mixSlider };
    juce::Label*  labels[]  = { &timeLabel,  &feedbackLabel,  &mixLabel };

    juce::FlexBox row;
    row.flexDirection  = juce::FlexBox::Direction::row;
    row.justifyContent = juce::FlexBox::JustifyContent::spaceAround;

    for (int i = 0; i < 3; ++i)
        row.items.add (juce::FlexItem().withFlex (1.0f).withMargin ((float) px (6)));

    row.performLayout (area);

    for (int i = 0; i < 3; ++i)
    {
        auto column = row.items[i].currentBounds.toNearestInt();
        labels[i]->setBounds (column.removeFromTop (px (20)));
        sliders[i]->setBounds (column);
    }
}
