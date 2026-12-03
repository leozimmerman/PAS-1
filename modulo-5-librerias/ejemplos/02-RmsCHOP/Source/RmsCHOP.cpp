#include "RmsCHOP.h"

#include <string>

using namespace TD;

// ==== Las funciones que busca TouchDesigner ====
//
// Al cargar el .plugin / .dll, TouchDesigner busca tres funciones con estos nombres exactos.
// Van en 'extern "C"' para que el compilador no les cambie el nombre, y con DLLEXPORT para que
// se vean desde afuera del archivo. Es el equivalente a createPluginFilter() en JUCE.
extern "C"
{

DLLEXPORT void FillCHOPPluginInfo (CHOP_PluginInfo* info)
{
    // Siempre así: la versión de la API con la que compilamos
    if (! info->setAPIVersion (CHOPCPlusPlusAPIVersion))
        return;

    // Nombre interno (mayúscula y después minúsculas o números) y el que se ve en TouchDesigner
    info->customOPInfo.opType->setString ("Pasrms");
    info->customOPInfo.opLabel->setString ("PAS RMS");
    info->customOPInfo.authorName->setString ("PAS 1");

    // Necesita exactamente una entrada: el audio
    info->customOPInfo.minInputs = 1;
    info->customOPInfo.maxInputs = 1;
}

DLLEXPORT CHOP_CPlusPlusBase* CreateCHOPInstance (const OP_NodeInfo* info)
{
    return new RmsCHOP (info);    // uno por cada CHOP que use el plugin
}

DLLEXPORT void DestroyCHOPInstance (CHOP_CPlusPlusBase* instance)
{
    delete (RmsCHOP*) instance;
}

} // extern "C"

//==============================================================================

RmsCHOP::RmsCHOP (const OP_NodeInfo*)
{
}

RmsCHOP::~RmsCHOP()
{
}

// ==== Cuándo se calcula ====
void RmsCHOP::getGeneralInfo (CHOP_GeneralInfo* info, const OP_Inputs*, void*)
{
    info->cookEveryFrameIfAsked = true;   // una vez por cuadro, mientras alguien use la salida
    info->timeslice = false;              // la salida tiene una cantidad fija de muestras (1)
}

// ==== Cómo es la salida ====
// Tantos canales como la entrada, con una sola muestra cada uno: el RMS.
bool RmsCHOP::getOutputInfo (CHOP_OutputInfo* info, const OP_Inputs* inputs, void*)
{
    const OP_CHOPInput* input = inputs->getInputCHOP (0);

    info->numChannels = (input != nullptr) ? input->numChannels : 1;
    info->numSamples = 1;
    info->startIndex = 0;
    return true;   // true = usá lo que pusimos acá (false = copiá la forma de la entrada)
}

// Los nombres de los canales de salida: rms1, rms2...
void RmsCHOP::getChannelName (int32_t index, OP_String* name, const OP_Inputs*, void*)
{
    std::string channelName = "rms" + std::to_string (index + 1);
    name->setString (channelName.c_str());
}

// ==== Parámetros ====
// Aparecen en la página "Custom" del CPlusPlus CHOP. El mismo suavizado que el slider del 02-RmsMeter (módulo 2).
void RmsCHOP::setupParameters (OP_ParameterManager* manager, void*)
{
    OP_NumericParameter smoothing;
    smoothing.name  = "Smoothing";   // nombre interno: mayúscula y sin espacios
    smoothing.label = "Smoothing";
    smoothing.defaultValues[0] = 0.8;
    smoothing.minSliders[0] = 0.0;
    smoothing.maxSliders[0] = 0.99;
    smoothing.minValues[0]  = 0.0;
    smoothing.maxValues[0]  = 0.99;
    smoothing.clampMins[0]  = true;
    smoothing.clampMaxes[0] = true;

    manager->appendFloat (smoothing);
}

// ==== El cálculo, una vez por cuadro ====
//
// Como processBlock, pero en vez de un juce::AudioBuffer recibimos un OP_CHOPInput:
//   input->numChannels       cuántos canales
//   input->numSamples        cuántas muestras llegaron (con audio a 44100 Hz y TouchDesigner a 60 cuadros
//                            por segundo, unas 735: lo que sonó desde el cuadro anterior)
//   input->getChannelData(c) puntero a la primera muestra del canal c  (como getReadPointer en JUCE)
//
// Y escribimos en output->channels[canal][muestra].
void RmsCHOP::execute (CHOP_Output* output, const OP_Inputs* inputs, void*)
{
    const OP_CHOPInput* input = inputs->getInputCHOP (0);
    if (input == nullptr)
        return;

    // Si cambió la cantidad de canales, preparar el medidor de nuevo (acá se puede pedir memoria:
    // TouchDesigner no tiene un hilo de audio con las reglas estrictas de un plugin).
    if (meter.getNumChannels() != input->numChannels)
        meter.prepare (input->numChannels);

    meter.setSmoothing ((float) inputs->getParDouble ("Smoothing"));

    for (int channel = 0; channel < output->numChannels; ++channel)
    {
        // ==== La librería: un puntero a las muestras, la cantidad y el canal ====
        float rms = meter.process (input->getChannelData (channel), input->numSamples, channel);
        output->channels[channel][0] = rms;
    }
}
