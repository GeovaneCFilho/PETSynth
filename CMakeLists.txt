cmake_minimum_required(VERSION 3.22)

# Static MSVC runtime: the plugin loads without the VC++ redistributable installed.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

project(PETSynth VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# JUCE is fetched at a pinned tag so builds are reproducible.
set(PETSYNTH_JUCE_TAG "8.0.12" CACHE STRING "JUCE tag used by PETSynth")

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        ${PETSYNTH_JUCE_TAG}
    GIT_SHALLOW    ON
)
FetchContent_MakeAvailable(JUCE)

# Hosts identify the plugin by these two codes. Changing them breaks saved sessions.
juce_add_plugin(PETSynth
    PRODUCT_NAME             "PETSynth"
    COMPANY_NAME             "PET EEL"
    PLUGIN_MANUFACTURER_CODE Manu
    PLUGIN_CODE              S3zc
    FORMATS                  VST3 Standalone
    IS_SYNTH                 TRUE
    NEEDS_MIDI_INPUT         TRUE
    NEEDS_MIDI_OUTPUT        FALSE
    IS_MIDI_EFFECT           FALSE
    VST3_CATEGORIES          Instrument Synth
)

juce_generate_juce_header(PETSynth)

target_sources(PETSynth PRIVATE
    src/PluginProcessor.cpp
    src/PluginEditor.cpp
)

juce_add_binary_data(PETSynthAssets SOURCES
    assets/ui/petsynth_botao_amarelo.png
    assets/ui/petsynth_botao_vermelho.png
    assets/ui/petsynth_fundo_texto.png
    assets/ui/petsynth_knob_filters.png
    assets/ui/petsynth_knob_preto.png
)

target_compile_definitions(PETSynth PUBLIC
    JUCE_STRICT_REFCOUNTEDPOINTER=1
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
)

target_link_libraries(PETSynth
    PRIVATE
        PETSynthAssets
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
