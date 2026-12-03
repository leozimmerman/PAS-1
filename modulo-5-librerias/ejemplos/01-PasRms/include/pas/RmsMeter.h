#pragma once

// ==== pas::RmsMeter ====
//
// El medidor de RMS del 02-RmsMeter (módulo 2), sacado de la app y convertido en una librería
// estática hecha con JUCE. La usa un CHOP de TouchDesigner (ejemplo 02), que no es un proyecto JUCE.
//
// Este archivo (el "header") dice QUÉ hace la librería: el nombre de la clase y de sus funciones.
// El CÓMO (las cuentas, con JUCE) está en src/RmsMeter.cpp.
//
// ==== Un header sin JUCE ====
// Acá no hay ningún #include de JUCE ni ningún tipo juce::...: solo C++ estándar (std::vector).
// JUCE queda escondido en el .cpp, que ya viene compilado dentro de la librería. Así, quien usa
// la librería solo necesita este archivo y el archivo de la librería (libPasRms.a / PasRms.lib):
// no necesita tener JUCE, ni su JuceHeader, ni saber que adentro hay JUCE.
//
// Uso:
//
//   pas::RmsMeter meter;
//   meter.prepare (2);                         // 2 canales
//   meter.setSmoothing (0.8f);                 // opcional
//
//   // por cada bloque de audio, por cada canal:
//   float rms = meter.process (samples, numSamples, channel);

#include <vector>

// "namespace": un apellido para nuestros nombres. La clase se llama pas::RmsMeter y no choca
// con otra RmsMeter que pueda tener otra librería.
namespace pas
{

class RmsMeter
{
public:
    // Prepara el medidor para una cantidad de canales y pone todo en cero.
    // Llamarlo antes de empezar. Acá se pide memoria.
    void prepare (int numChannels);

    // Suavizado, de 0 a 1 (como el slider del 02-RmsMeter).
    // 0 = el valor salta con cada bloque; cerca de 1 = se mueve lento.
    void setSmoothing (float n);

    // Calcula el RMS de un bloque de muestras de un canal, lo suaviza y lo devuelve.
    //   samples:    puntero a la primera muestra del bloque
    //   numSamples: cuántas muestras hay
    //   channel:    de qué canal son (cada canal tiene su propio valor suavizado)
    //
    // "const float*" + cantidad es la forma más simple de pasar audio: la entienden JUCE,
    // TouchDesigner y casi cualquier framework de audio. No pide memoria.
    float process (const float* samples, int numSamples, int channel);

    // El último valor suavizado de un canal (0 si el canal no existe).
    float getRms (int channel) const;

    int getNumChannels() const;

private:
    std::vector<float> smoothedRms;   // un valor por canal
    float smoothing = 0.8f;
};

} // namespace pas
