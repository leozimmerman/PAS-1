#pragma once

// El header de TouchDesigner. No está en el repo: viene con TouchDesigner, y el CMakeLists.txt
// lo busca en la instalación (TD_SDK_DIR). Así coincide con tu versión de TouchDesigner.
#include "CHOP_CPlusPlusBase.h"

// La librería del ejemplo 01. Solo el header público: no trae nada de JUCE (JUCE está adentro
// de la librería ya compilada, libPasRms.a / PasRms.lib).
#include "pas/RmsMeter.h"

// ==== Un CHOP de TouchDesigner hecho en C++ ====
//
// TouchDesigner carga este código como un plugin (un .plugin en Mac, un .dll en Windows) dentro
// de un CPlusPlus CHOP. Igual que con JUCE, nosotros escribimos una clase que hereda de otra
// (acá CHOP_CPlusPlusBase) y TouchDesigner llama a sus funciones:
//
//   JUCE (plugin)          TouchDesigner (CHOP)
//   prepareToPlay     ->   getOutputInfo   (cuántos canales y muestras vamos a dar)
//   processBlock      ->   execute         (una vez por cuadro: leer la entrada, escribir la salida)
//   createParameters  ->   setupParameters (los parámetros que aparecen en el CHOP)
//
// Entra audio (por ejemplo, de un Audio Device In CHOP) y sale un solo número por canal:
// el RMS de lo que llegó desde el cuadro anterior.
class RmsCHOP : public TD::CHOP_CPlusPlusBase
{
public:
    RmsCHOP (const TD::OP_NodeInfo* info);
    ~RmsCHOP() override;

    void getGeneralInfo (TD::CHOP_GeneralInfo* info, const TD::OP_Inputs* inputs, void* reserved) override;
    bool getOutputInfo (TD::CHOP_OutputInfo* info, const TD::OP_Inputs* inputs, void* reserved) override;
    void getChannelName (int32_t index, TD::OP_String* name, const TD::OP_Inputs* inputs, void* reserved) override;

    void execute (TD::CHOP_Output* output, const TD::OP_Inputs* inputs, void* reserved) override;

    void setupParameters (TD::OP_ParameterManager* manager, void* reserved) override;

private:
    pas::RmsMeter meter;
};
