// La implementación: acá sí usamos JUCE. Este archivo se compila una sola vez, al compilar la
// librería; quien la usa recibe el resultado ya compilado y nunca ve este #include.
#include <juce_audio_basics/juce_audio_basics.h>

#include "pas/RmsMeter.h"

namespace pas
{

void RmsMeter::prepare (int numChannels)
{
    // assign: numChannels lugares, todos en 0
    smoothedRms.assign ((size_t) juce::jmax (0, numChannels), 0.0f);
}

void RmsMeter::setSmoothing (float n)
{
    // jlimit (de JUCE): lo dejamos entre 0 y 0.999. Con n = 1 el valor no cambiaría nunca.
    smoothing = juce::jlimit (0.0f, 0.999f, n);
}

float RmsMeter::process (const float* samples, int numSamples, int channel)
{
    // isPositiveAndBelow (de JUCE): 0 <= channel < getNumChannels()
    if (! juce::isPositiveAndBelow (channel, getNumChannels()) || samples == nullptr || numSamples <= 0)
        return 0.0f;   // nada que medir: no dividir por cero ni leer fuera del vector

    // ==== RMS del bloque, con JUCE ====
    // La misma cuenta del 02-RmsMeter:
    //
    //              ___________________________________
    //   RMS  =   \/ (x[0]² + x[1]² + ... + x[N-1]²) / N
    //
    //   https://en.wikipedia.org/wiki/Root_mean_square
    //
    // En el módulo 2 la escribimos a mano. Acá la hace JUCE: getRMSLevel de juce::AudioBuffer.
    // Para usarla, "envolvemos" las muestras en un AudioBuffer que NO copia nada: apunta a la
    // misma memoria (un canal, numSamples muestras).
    //
    //   samples ──> [ m0 | m1 | m2 | ... | m(N-1) ]   <── view.getReadPointer (0)
    //
    // El AudioBuffer pide punteros que se pueden escribir (float*), y el nuestro es de solo
    // lectura (const float*): const_cast le saca el "const". Es seguro porque getRMSLevel solo lee.
    float* channels[] = { const_cast<float*> (samples) };
    juce::AudioBuffer<float> view (channels, 1, numSamples);

    float blockRms = view.getRMSLevel (0, 0, numSamples);

    // ==== Suavizado (escrito a mano, como en el 02-RmsMeter) ====
    //     nuevoValor = ultimoValor * n + nuevoValor * (1 - n)
    // La diferencia: en la app se suavizaba en el Timer (30 veces por segundo); acá, una vez por bloque.
    float& last = smoothedRms[(size_t) channel];
    last = last * smoothing + blockRms * (1.0f - smoothing);

    return last;
}

float RmsMeter::getRms (int channel) const
{
    if (! juce::isPositiveAndBelow (channel, getNumChannels()))
        return 0.0f;

    return smoothedRms[(size_t) channel];
}

int RmsMeter::getNumChannels() const
{
    return (int) smoothedRms.size();
}

} // namespace pas
