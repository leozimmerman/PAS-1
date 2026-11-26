#include "MainComponent.h"

MainComponent::MainComponent()
{
    // ---- El sample ----
    addAndMakeVisible (loadButton);
    addAndMakeVisible (fileLabel);
    loadButton.onClick = [this] { chooseFile(); };
    fileLabel.setText ("Sin sample (hay algunos en PAS-1/audiofiles)", juce::dontSendNotification);

    formatManager.registerBasicFormats();

    // ---- Parámetros ----
    setupSlider (volumeSlider,  volumeLabel,  0.0,   1.0, volume,  "");
    setupSlider (attackSlider,  attackLabel,  0.001, 1.0, attack,  " s");
    setupSlider (releaseSlider, releaseLabel, 0.005, 2.0, release, " s");

    // La nota raíz es un número entero; el texto muestra también su nombre (60 -> "60 (C3)").
    rootNoteSlider.setRange (24, 96, 1);
    rootNoteSlider.setValue (rootNote);
    rootNoteSlider.textFromValueFunction = [] (double value)
    {
        return juce::String ((int) value) + " (" + juce::MidiMessage::getMidiNoteName ((int) value, true, true, 3) + ")";
    };
    rootNoteSlider.updateText();
    rootNoteSlider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 80, 20);
    rootNoteSlider.onValueChange = [this] { rootNote = (int) rootNoteSlider.getValue(); };
    addAndMakeVisible (rootNoteSlider);
    addAndMakeVisible (rootNoteLabel);

    interpolateButton.setToggleState (interpolate, juce::dontSendNotification);
    interpolateButton.onClick = [this] { interpolate = interpolateButton.getToggleState(); };
    addAndMakeVisible (interpolateButton);

    // ---- MIDI ----
    addAndMakeVisible (keyboardComponent);
    addAndMakeVisible (noteLabel);
    keyboardComponent.setLowestVisibleKey (36);

    setSize (700, 560);
    setAudioChannels (0, 2); // 0 entradas, 2 salidas (estéreo)

    // Entrada MIDI de hardware (igual que en el ejemplo 03 del módulo 3).
    for (auto& input : juce::MidiInput::getAvailableDevices())
        deviceManager.setMidiInputDeviceEnabled (input.identifier, true);

    deviceManager.addMidiInputDeviceCallback ("", &midiCollector);

    startTimerHz (30);
}

MainComponent::~MainComponent()
{
    deviceManager.removeMidiInputDeviceCallback ("", &midiCollector);
    shutdownAudio();
}

void MainComponent::setupSlider (juce::Slider& slider, juce::Label& label, double min, double max,
                                 std::atomic<float>& parameter, const juce::String& suffix)
{
    slider.setRange (min, max, 0.001);
    slider.setValue (parameter);
    slider.setTextValueSuffix (suffix);
    slider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 80, 20);
    slider.onValueChange = [&slider, &parameter] { parameter = (float) slider.getValue(); };
    addAndMakeVisible (slider);
    addAndMakeVisible (label);
}

//==============================================================================
// ==== Cargar el sample en memoria ====
//
// Un sampler, carga el archivo entero en un AudioBuffer antes de tocarlo:
// así puede empezar al instante, leer más rápido o más lento, o saltar a cualquier lugar.
//
//   archivo en disco  --(se lee una vez)-->  sampleBuffer (en memoria)
//
//   sampleBuffer:  canal 0 | m0 | m1 | m2 | m3 | ... | m(N-1) |
//                  canal 1 | m0 | m1 | m2 | m3 | ... | m(N-1) |   (si es estéreo)
//
// un minuto estéreo a 48 kHz son 48000 * 60 * 2 = 5.760.000 floats (unos 23 MB).

void MainComponent::chooseFile()
{
    chooser = std::make_unique<juce::FileChooser> ("Elegir un sample", juce::File(),
                                                   formatManager.getWildcardForAllFormats());

    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [this] (const juce::FileChooser& fc)
                          {
                              if (fc.getResult().existsAsFile())
                                  loadFile (fc.getResult());
                          });
}

void MainComponent::loadFile (const juce::File& file)
{
    std::unique_ptr<juce::AudioFormatReader> reader (formatManager.createReaderFor (file));
    if (reader == nullptr)
        return; // no es un archivo de audio que se pueda leer

    // Para no llenar la memoria, cargamos como mucho 60 segundos.
    int maxSamples = (int) (60.0 * reader->sampleRate);
    int numSamples = (int) juce::jmin ((juce::int64) maxSamples, reader->lengthInSamples);
    int numChannels = (int) juce::jmin (reader->numChannels, 2u); // mono o estéreo

    // 1. Leer el archivo a un buffer nuevo (esto tarda: lo hacemos sin molestar al audio, en Main Thread).
    juce::AudioBuffer<float> newBuffer (numChannels, numSamples);
    reader->read (&newBuffer, 0, numSamples, 0, true, true);

    // 2. Reemplazar el sample que usa el hilo de audio.
    // Si lo cambiáramos mientras getNextAudioBlock lo está leyendo, podría leer memoria que ya no existe.
    // El deviceManager tiene un "candado" (lock) que el hilo de audio toma cada vez que calcula un bloque:
    // mientras lo tenemos nosotros, el audio espera. Por eso adentro solo hacemos cosas rápidas, y la lectura del archivo quedo por fuera.
    {
        const juce::ScopedLock lock (deviceManager.getAudioCallbackLock());

        sampleBuffer = std::move (newBuffer);  // "move": pasa los datos sin copiarlos
        fileSampleRate = reader->sampleRate;
        stage = Idle;                          // si algo estaba sonando, se corta
        envelope = 0.0f;
        currentNote = -1;
    }   // acá se suelta el candado

    fileLabel.setText (file.getFileName()
                           + "   " + juce::String (numChannels) + " canal(es)"
                           + "   " + juce::String (numSamples / fileSampleRate, 2) + " s"
                           + "   " + juce::String (fileSampleRate, 0) + " Hz",
                       juce::dontSendNotification);
    repaint();
}

//==============================================================================

void MainComponent::prepareToPlay (int, double sampleRate)
{
    sr = sampleRate;
    stage = Idle;
    envelope = 0.0f;
    midiCollector.reset (sampleRate);
}

void MainComponent::getNextAudioBlock (const juce::AudioSourceChannelInfo& bufferToFill)
{
    auto* buffer = bufferToFill.buffer;

    // Empezamos con silencio: si no suena ninguna nota, el bloque queda así.
    bufferToFill.clearActiveBufferRegion();

    // ==== 1. MIDI: igual que en el ejemplo 03 del módulo 3 ====
    // (los mensajes se atienden al principio del bloque; el ejemplo 04 del módulo 3 explica el problema)
    juce::MidiBuffer midi;
    midiCollector.removeNextBlockOfMessages (midi, bufferToFill.numSamples);
    keyboardState.processNextMidiBuffer (midi, bufferToFill.startSample, bufferToFill.numSamples, true);

    for (const auto metadata : midi)
        handleMidiMessage (metadata.getMessage());

    // ==== 2. Leer el sample ====
    float vol = volume;
    int fileLength   = sampleBuffer.getNumSamples();
    int fileChannels = sampleBuffer.getNumChannels();

    for (int i = 0; i < bufferToFill.numSamples; ++i)
    {
        if (stage == Idle)
            break; // no suena nada: el resto del bloque queda en silencio

        float env = nextEnvelopeValue();

        int index = bufferToFill.startSample + i;
        for (int channel = 0; channel < buffer->getNumChannels(); ++channel)
        {
            // Si el sample es mono, el canal 0 va a los dos parlantes.
            int fileChannel = juce::jmin (channel, fileChannels - 1);

            float sample = readSample (fileChannel, position);
            buffer->setSample (channel, index, sample * env * velocityGain * vol);
        }

        // Avanzar la posición de lectura (ver "Transposición" más abajo).
        // El step está dado por la nota MIDI tocada.
        position += step;

        // ==== Fin del sample ====
        // readSample lee la muestra de position y la siguiente: la última que podemos usar es la N-2.
        // Al llegar al final, la nota se apaga aunque la tecla siga apretada (sampler "one shot").
        // Si el archivo no termina en silencio, acá se escucha un click: muchos samplers hacen
        // un fade out corto antes del final (o el sample se edita para que termine en cero).
        if (position >= fileLength - 1)
        {
            stage = Idle; // Stage Idle asegura que siga leyendo por position por fuera del archivo.
            envelope = 0.0f;
            currentNote = -1;
        }
    }

    shownPosition = (stage == Idle) ? -1.0 : position;
}

void MainComponent::releaseResources()
{
}

//==============================================================================
// ==== Posición fraccionaria e interpolación lineal ====
//
// Cuando el paso no es 1, position cae entre dos muestras del archivo (por ejemplo, 10.25).
// Hay dos formas simples de obtener un valor:
//
//   - Redondear para abajo: usar la muestra 10 y tirar el ",25". Es rápido pero agrega
//     distorsión (se escucha como un "granulado", sobre todo al bajar mucho la nota).
//
//   - Interpolación lineal: unir con una recta la muestra 10 (a) y la 11 (b)
//     y tomar el punto que está a un 25 % del camino:
//
//         muestra   10                     11
//                   a -----*-------------- b
//                          ^ 10.25
//
//         valor = a + (b - a) * frac        (frac = 0.25)
//
//   https://en.wikipedia.org/wiki/Linear_interpolation
//
// Es la misma interpolación que la tabla de ondas del ejemplo 01 del módulo 3.

float MainComponent::readSample (int channel, double readPosition)
{
    int   index = (int) readPosition;              // parte entera:  10.25 -> 10
    float frac  = (float) (readPosition - index);  // parte decimal: 10.25 -> 0.25

    float a = sampleBuffer.getSample (channel, index);

    if (! interpolate)
        return a;

    float b = sampleBuffer.getSample (channel, index + 1);
    return a + (b - a) * frac;
}

//==============================================================================
// ==== Disparo por MIDI y transposición ====
//
// Cada nota arranca el sample desde el principio (position = 0) y elige a qué velocidad leerlo.
//
// Transposición: leer el sample más rápido sube la altura (y lo acorta); más lento la baja (y lo alarga).
// Igual que en un tocadiscos: el doble de velocidad suena una octava arriba.
// Si la nota raíz es la nota en la que el sample suena "tal cual", la velocidad para otra nota es:
//
//   ratio = 2^((nota - notaRaiz) / 12)
//
//   nota = raíz       -> ratio 1     (suena igual)
//   nota = raíz + 12  -> ratio 2     (una octava arriba, dura la mitad)
//   nota = raíz - 12  -> ratio 0.5   (una octava abajo, dura el doble)
//   nota = raíz + 7   -> ratio 1.498 (una quinta arriba)
//
//   https://en.wikipedia.org/wiki/Equal_temperament   (la fórmula de la frecuencia de cada semitono)
//
// Corrección del sample rate: si el archivo está grabado a 44100 Hz y la placa de audio funciona
// a 48000 Hz, leer una muestra del archivo por cada muestra de salida lo haría sonar más agudo
// (y más rápido) de lo que es. Por eso el paso también multiplica por fileSampleRate / sr:
//
//   paso = ratio * fileSampleRate / sr
//
//   44100 Hz -> 48000 Hz, nota = raíz:  paso = 1 * 44100 / 48000 = 0.919
//
// Con un paso que no es 1, position deja de ser un número entero (ver "Posición fraccionaria").
//
// Si llega una nota nueva mientras suena otra, el sample vuelve a empezar desde 0: ese salto
// puede hacer un click. Para evitarlo haría falta una segunda voz que termine la nota anterior.

void MainComponent::handleMidiMessage (const juce::MidiMessage& message)
{
    if (sampleBuffer.getNumSamples() < 2)
        return; // todavía no hay sample

    if (message.isNoteOn())
    {
        currentNote = message.getNoteNumber();

        double ratio = std::pow (2.0, (currentNote - rootNote) / 12.0);
        step = ratio * fileSampleRate / sr; // en caso de que el SR del archivo sea distinto al de la aplicación.

        position = 0.0;                              // desde el principio del sample
        velocityGain = message.getVelocity() / 127.0f;
        stage = Attack;

        lastNote = currentNote;
    }
    else if (message.isNoteOff())
    {
        if (message.getNoteNumber() == currentNote && stage != Idle)
        {
            stage = Release;
            releaseStep = envelope / (release * (float) sr);
            currentNote = -1;
        }
    }
}

//==============================================================================
// ==== Envolvente: attack y release ====
//
// Es la ADSR del ejemplo 02 del módulo 3 sin decay ni sustain variable: sube en "attack" segundos,
// se queda en 1 mientras la tecla está apretada y baja en "release" segundos al soltarla.
//
//   1 |   ______________
//     |  /              \
//   0 | /                \______
//     |-A-|              |--R--|
//     ^ apretás          ^ soltás
//
// Aunque el sample ya tenga su propia forma (un golpe, una nota de guitarra), esta envolvente
// hace falta para que no haya clicks: sin attack el sonido empieza de golpe en el valor que
// tenga la primera muestra, y sin release se corta de golpe al soltar la tecla.
// Con unos pocos milisegundos alcanza: el attack de 5 ms casi no se oye, pero evita el click.

float MainComponent::nextEnvelopeValue()
{
    if (stage == Attack)
    {
        envelope += 1.0f / (attack * (float) sr);
        if (envelope >= 1.0f)
        {
            envelope = 1.0f;
            stage = Sustain;
        }
    }
    else if (stage == Sustain)
    {
        envelope = 1.0f;
    }
    else if (stage == Release)
    {
        envelope -= releaseStep;
        if (envelope <= 0.0f)
        {
            envelope = 0.0f;
            stage = Idle;
        }
    }
    else // Idle
    {
        envelope = 0.0f;
    }

    return envelope;
}

//==============================================================================
// Interfaz gráfica

void MainComponent::timerCallback()
{
    repaint (waveformArea); // para mover la línea de la posición de lectura

    int note = lastNote;
    if (note < 0)
    {
        noteLabel.setText ("Teclado: clic con el mouse o teclas A S D F...", juce::dontSendNotification);
        return;
    }

    // Las mismas cuentas que handleMidiMessage, para mostrarlas
    double ratio    = std::pow (2.0, (note - rootNote) / 12.0);
    double deviceSr = deviceManager.getAudioDeviceSetup().sampleRate;
    double shownStep = ratio * fileSampleRate / deviceSr;

    noteLabel.setText ("Nota " + juce::String (note)
                           + "   ratio " + juce::String (ratio, 3)
                           + "   step = " + juce::String (ratio, 3)
                           + " x " + juce::String (fileSampleRate, 0)
                           + " / " + juce::String (deviceSr, 0)
                           + " = " + juce::String (shownStep, 3),
                       juce::dontSendNotification);
}

void MainComponent::paint (juce::Graphics& g)
{
    g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));

    // ==== Dibujar el sample ====
    g.setColour (juce::Colours::black);
    g.fillRect (waveformArea);

    int numSamples = sampleBuffer.getNumSamples();
    if (numSamples == 0)
        return;

    // Para cada columna de píxeles buscamos la muestra más baja y la más alta del tramo
    // del sample que le toca, y dibujamos una línea vertical entre las dos (solo el canal 0).
    int width   = waveformArea.getWidth();
    float top    = (float) waveformArea.getY();
    float height = (float) waveformArea.getHeight();

    g.setColour (juce::Colours::lightgreen);
    for (int x = 0; x < width; ++x)
    {
        int start = (int) ((juce::int64) numSamples * x / width);
        int end   = (int) ((juce::int64) numSamples * (x + 1) / width);
        auto range = sampleBuffer.findMinMax (0, start, juce::jmax (1, end - start));

        // De -1..1 a píxeles: +1 arriba, -1 abajo
        float yMax = top + height * (1.0f - range.getEnd())   / 2.0f;
        float yMin = top + height * (1.0f - range.getStart()) / 2.0f;
        g.drawVerticalLine (waveformArea.getX() + x, yMax, yMin);
    }

    // Línea de la posición de lectura
    double pos = shownPosition;
    if (pos >= 0.0)
    {
        float x = (float) waveformArea.getX() + (float) (pos / numSamples) * (float) width;
        g.setColour (juce::Colours::red);
        g.drawVerticalLine ((int) x, top, top + height);
    }
}

void MainComponent::resized()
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
