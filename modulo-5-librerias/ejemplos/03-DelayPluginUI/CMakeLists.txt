# ------------------------------------------------------------------------------
# DelayPluginUI: el mismo proyecto que DelayPluginUI.jucer, descrito con CMake.
#
#   cmake -B build                          (busca JUCE al lado del repo: ../JUCE)
#   cmake -B build -DJUCE_PATH=/ruta/a/JUCE (o indicá dónde está)
#   cmake --build build
#
# Si no encuentra JUCE, lo descarga de GitHub (hace falta internet la 1ra vez).
# ------------------------------------------------------------------------------
cmake_minimum_required (VERSION 3.22)
project (DelayPluginUI VERSION 1.0.0)

set (CMAKE_CXX_STANDARD 17)

set_property (GLOBAL PROPERTY USE_FOLDERS YES)
option (JUCE_ENABLE_MODULE_SOURCE_GROUPS "Mostrar los módulos de JUCE en el IDE" ON)

# --- 1. Encontrar JUCE (PAS-1/<módulo>/ejemplos/<ejemplo> → ../../../../JUCE) ---
set (JUCE_PATH "${CMAKE_CURRENT_LIST_DIR}/../../../../JUCE" CACHE PATH "Carpeta de JUCE")

if (EXISTS "${JUCE_PATH}/CMakeLists.txt")
    add_subdirectory ("${JUCE_PATH}" JUCE)
else()
    include (FetchContent)
    FetchContent_Declare (JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        9.0.5
        GIT_SHALLOW    ON)
    FetchContent_MakeAvailable (JUCE)
endif()

# --- 2. Declarar el plugin -----------------------------------------------------
# En vez de juce_add_gui_app (las apps), juce_add_plugin.
#
# FORMATS: VST3 (casi todos los DAW), AU (Logic, GarageBand; solo en Mac) y Standalone
# (el plugin como app, para probarlo sin DAW). En Windows y Linux, AU se ignora.
if (APPLE)
    set (PLUGIN_FORMATS VST3 AU Standalone)
else()
    set (PLUGIN_FORMATS VST3 Standalone)
endif()

juce_add_plugin (DelayPluginUI
    PRODUCT_NAME "DelayPluginUI"
    COMPANY_NAME "PAS1"
    BUNDLE_ID    "ar.edu.una.pas1.DelayPluginUI"
    DESCRIPTION  "Delay con UI (ejemplo PAS 1)"

    # Códigos de 4 letras que identifican al fabricante y al plugin (el host los usa para
    # reconocerlo, por ejemplo al abrir un proyecto). Ver el README.
    #   fabricante: al menos una mayúscula  |  plugin: exactamente una mayúscula
    PLUGIN_MANUFACTURER_CODE Pas1
    PLUGIN_CODE              Dlyu

    IS_SYNTH          FALSE    # es un efecto: recibe audio
    NEEDS_MIDI_INPUT  FALSE
    NEEDS_MIDI_OUTPUT FALSE

    # TRUE: después de compilar, copia el plugin a la carpeta de plugins del sistema
    # (ver el README; en Windows hace falta abrir Visual Studio como administrador).
    COPY_PLUGIN_AFTER_BUILD FALSE

    FORMATS ${PLUGIN_FORMATS})

juce_generate_juce_header (DelayPluginUI)

# --- 3. Archivos fuente (los mismos que usa el .jucer) ------------------------
set (SOURCES
    Source/PluginProcessor.h
    Source/PluginProcessor.cpp
    Source/PluginEditor.h
    Source/PluginEditor.cpp)

target_sources (DelayPluginUI PRIVATE ${SOURCES})
source_group (TREE "${CMAKE_CURRENT_SOURCE_DIR}" FILES ${SOURCES})

target_compile_definitions (DelayPluginUI PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

# --- 4. Recursos: la fuente, embebida en el plugin (BinaryData) -----------------
# juce_add_binary_data convierte cada archivo en un arreglo de bytes dentro del código:
# en C++ quedan como BinaryData::SpaceMonoRegular_ttf y BinaryData::SpaceMonoRegular_ttfSize.
# Es lo mismo que hace Projucer con los archivos marcados como "Binary Resource".
juce_add_binary_data (DelayPluginUIData
    SOURCES
        Resources/SpaceMono-Regular.ttf
        Resources/SpaceMono-Bold.ttf)

# --- 5. Módulos de JUCE -------------------------------------------------------
target_link_libraries (DelayPluginUI
    PRIVATE
        DelayPluginUIData
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags)
