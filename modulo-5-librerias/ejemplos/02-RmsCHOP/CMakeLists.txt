# ------------------------------------------------------------------------------
# RmsCHOP: un CHOP de TouchDesigner (C++) que usa la librería estática PasRms del ejemplo 01.
# Solo Mac y Windows (TouchDesigner no corre en Linux).
#
# ANTES: compilar la librería en Release con Projucer (ver el README de 01-PasRms).
#
#   macOS:    cmake -B build -DCMAKE_BUILD_TYPE=Release   y   cmake --build build
#   Windows:  cmake -B build                              y   cmake --build build --config Release
#
# Si TouchDesigner no está en el lugar de siempre:
#   cmake -B build -DTD_SDK_DIR="/ruta/a/TouchDesigner/Samples/CPlusPlus/CHOP"
# ------------------------------------------------------------------------------
cmake_minimum_required (VERSION 3.22)
project (RmsCHOP VERSION 1.0.0 LANGUAGES CXX)

set (CMAKE_CXX_STANDARD 17)

# --- 1. Los headers de TouchDesigner -------------------------------------------
# No están en el repo: los trae TouchDesigner, en el ejemplo de C++ CHOP de su instalación
# (CHOP_CPlusPlusBase.h y CPlusPlus_Common.h). Usar los de tu instalación asegura que coincidan
# con tu versión de TouchDesigner.
if (APPLE)
    set (TD_SDK_DEFAULT "/Applications/TouchDesigner.app/Contents/Resources/tfs/Samples/CPlusPlus/CHOP")
elseif (WIN32)
    set (TD_SDK_DEFAULT "C:/Program Files/Derivative/TouchDesigner/Samples/CPlusPlus/CHOP")
else()
    message (FATAL_ERROR "TouchDesigner solo existe para Mac y Windows")
endif()

set (TD_SDK_DIR "${TD_SDK_DEFAULT}" CACHE PATH "Carpeta con CHOP_CPlusPlusBase.h")

if (NOT EXISTS "${TD_SDK_DIR}/CHOP_CPlusPlusBase.h")
    message (FATAL_ERROR "No encuentro CHOP_CPlusPlusBase.h en ${TD_SDK_DIR}.\n"
                         "Indicá la carpeta con -DTD_SDK_DIR=\"/ruta/a/Samples/CPlusPlus/CHOP\"")
endif()

# --- 2. La librería PasRms, ya compilada (el ejemplo 01) -------------------------
# No compilamos la librería acá: usamos el archivo que generó Projucer (en Release).
# Necesitamos dos cosas: la carpeta del header (include/) y el archivo de la librería.
set (PAS_RMS_DIR "${CMAKE_CURRENT_LIST_DIR}/../01-PasRms" CACHE PATH "Carpeta del ejemplo 01-PasRms")

if (APPLE)
    set (PAS_RMS_LIB_DEFAULT "${PAS_RMS_DIR}/Builds/MacOSX/build/Release/libPasRms.a")
else()
    set (PAS_RMS_LIB_DEFAULT "${PAS_RMS_DIR}/Builds/VisualStudio2022/x64/Release/Static Library/PasRms.lib")
endif()

# Con Visual Studio 2026: -DPAS_RMS_LIB=".../Builds/VisualStudio2026/x64/Release/Static Library/PasRms.lib"
set (PAS_RMS_LIB "${PAS_RMS_LIB_DEFAULT}" CACHE FILEPATH "La librería compilada (libPasRms.a / PasRms.lib)")

if (NOT EXISTS "${PAS_RMS_LIB}")
    message (FATAL_ERROR "No encuentro la librería en ${PAS_RMS_LIB}.\n"
                         "Primero compilá 01-PasRms en Release con Projucer (ver su README),\n"
                         "o indicá dónde está con -DPAS_RMS_LIB=\"/ruta/a/la/libreria\"")
endif()

# --- 3. El plugin de TouchDesigner -------------------------------------------------
# MODULE: una librería que se carga en tiempo de ejecución (como un plugin de audio).
add_library (RmsCHOP MODULE
    Source/RmsCHOP.h
    Source/RmsCHOP.cpp)

# SYSTEM: son headers de otro (TouchDesigner); el compilador no muestra sus warnings.
target_include_directories (RmsCHOP SYSTEM PRIVATE "${TD_SDK_DIR}")

# El header público de la librería: no incluye nada de JUCE, así que no hace falta JUCE acá.
target_include_directories (RmsCHOP PRIVATE "${PAS_RMS_DIR}/include")

# "Linkear" (pegar) la librería compilada dentro del plugin
target_link_libraries (RmsCHOP PRIVATE "${PAS_RMS_LIB}")

if (APPLE)
    # La librería lleva JUCE adentro, y JUCE usa partes de macOS (los "frameworks") que hay que
    # nombrar al linkear: los que pide cada módulo de JUCE en su header (OSXFrameworks).
    #   juce_core: Cocoa Foundation IOKit Security     juce_audio_basics: Accelerate
    target_link_libraries (RmsCHOP PRIVATE
        "-framework Cocoa" "-framework Foundation" "-framework IOKit"
        "-framework Security" "-framework Accelerate")

    # En Mac, TouchDesigner carga "bundles" .plugin (una carpeta con el binario adentro)
    set_target_properties (RmsCHOP PROPERTIES
        BUNDLE TRUE
        BUNDLE_EXTENSION plugin
        MACOSX_BUNDLE_GUI_IDENTIFIER "ar.edu.una.pas1.RmsCHOP"
        MACOSX_BUNDLE_BUNDLE_NAME "RmsCHOP"
        MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_LIST_DIR}/Info.plist.in")   # tipo BNDL, como el ejemplo de TouchDesigner
endif()

if (MSVC)
    # La librería de Projucer usa el runtime de C++ "MultiThreadedDLL" (/MD); el CHOP tiene que usar
    # el mismo, o no linkea. Es el que CMake usa por defecto: lo dejamos escrito para que se vea.
    set_property (TARGET RmsCHOP PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")
endif()
# En Windows sale RmsCHOP.dll.
