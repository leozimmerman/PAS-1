// ==== Prueba de la librería, desde un programa sin JUCE ====
//
// Este programa no incluye nada de JUCE: solo el header público. JUCE está adentro de la librería.
// Un programa de consola que genera un seno, lo mide con pas::RmsMeter y compara con el valor
// que tiene que dar. El RMS de un seno de amplitud 1 es 1 / raíz de 2 = 0.7071.
//   https://en.wikipedia.org/wiki/Root_mean_square#In_waveform_combinations
//
// Si la cuenta da bien, el programa termina con 0 ("todo bien"); si no, con 1.

#include "pas/RmsMeter.h"

#include <cmath>
#include <cstdio>
#include <vector>

int main()
{
    const float sr = 48000.0f;
    const float frequency = 1000.0f;     // 48 muestras por ciclo: un bloque de 480 tiene 10 ciclos justos
    const int   blockSize = 480;
    const float pi = 3.14159265f;

    // Un bloque con un seno de amplitud 1
    std::vector<float> block ((size_t) blockSize);
    for (int i = 0; i < blockSize; ++i)
        block[(size_t) i] = std::sin (2.0f * pi * frequency * (float) i / sr);

    pas::RmsMeter meter;
    meter.prepare (1);
    meter.setSmoothing (0.0f);           // sin suavizado: el RMS del bloque, tal cual

    float rms = meter.process (block.data(), blockSize, 0);
    float expected = 1.0f / std::sqrt (2.0f);

    std::printf ("RMS medido:   %.4f\n", rms);
    std::printf ("RMS esperado: %.4f\n", expected);

    // Con suavizado, el valor se acerca de a poco: lo mostramos bloque a bloque.
    meter.prepare (1);
    meter.setSmoothing (0.8f);
    std::printf ("Con suavizado 0.8, bloque a bloque:");
    for (int b = 0; b < 10; ++b)
        std::printf (" %.3f", meter.process (block.data(), blockSize, 0));
    std::printf ("\n");

    if (std::fabs (rms - expected) > 0.001f)
    {
        std::printf ("MAL\n");
        return 1;
    }

    std::printf ("OK\n");
    return 0;
}
