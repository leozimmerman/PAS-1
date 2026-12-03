# ------------------------------------------------------------------------------
# PasRms: la librería estática de PasRms.jucer, descrita con CMake. Lleva JUCE adentro.
#
#   cmake -B build                          (busca JUCE al lado del repo: ../JUCE)
#   cmake --build build
#   ./build/pas_rms_test                    (la prueba; en Windows: build\Debug\pas_rms_test.exe)
#
# El CHOP del ejemplo 02 usa la librería que genera Projucer; esto es la alternativa con CMake
# y la forma más fácil de correr la prueba.
# ------------------------------------------------------------------------------
cmake_minimum_required (VERSION 3.22)
project (PasRms VERSION 1.0.0)

set (CMAKE_CXX_STANDARD 17)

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

# --- 2. La librería --------------------------------------------------------------
# JUCE no tiene una función juce_add_library: se usa el add_library normal de CMake y se le
# enlazan los módulos de JUCE. Los módulos de JUCE son código fuente: al enlazarlos, se compilan
# DENTRO de la librería. Por eso la librería lleva JUCE adentro.
add_library (PasRms STATIC
    include/pas/RmsMeter.h
    src/RmsMeter.cpp)

# PUBLIC: quien use PasRms también ve la carpeta include/ (el header público, sin JUCE).
target_include_directories (PasRms PUBLIC include)

# PRIVATE: JUCE es un detalle de la implementación; quien use la librería no lo ve.
# Los mismos módulos que el .jucer: solo los que usa la librería (juce_audio_basics trae juce_core).
target_link_libraries (PasRms
    PRIVATE
        juce::juce_audio_basics
        juce::juce_recommended_config_flags)

target_compile_definitions (PasRms PRIVATE
    JUCE_STANDALONE_APPLICATION=1      # lo mismo que pone Projucer en una librería
    JUCE_USE_CURL=0
    JUCE_WEB_BROWSER=0)

# --- 3. La prueba: un programa SIN JUCE que usa la librería -------------------------
# test/main.cpp solo incluye "pas/RmsMeter.h". CMake agrega solo lo que necesita para linkear
# (los frameworks de macOS que pide JUCE, por ejemplo).
if (PROJECT_IS_TOP_LEVEL)
    add_executable (pas_rms_test test/main.cpp)
    target_link_libraries (pas_rms_test PRIVATE PasRms)
endif()
