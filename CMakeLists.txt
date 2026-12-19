cmake_minimum_required(VERSION 3.22)

project(EvolutionPoly VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ==============================================================================
# 1. Locate JUCE
# ==============================================================================
if(DEFINED JUCE_DIR AND EXISTS "${JUCE_DIR}/CMakeLists.txt")
    add_subdirectory("${JUCE_DIR}" "${CMAKE_BINARY_DIR}/JUCE" EXCLUDE_FROM_ALL)
elseif(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/JUCE/CMakeLists.txt")
    add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/JUCE" EXCLUDE_FROM_ALL)
else()
    include(FetchContent)
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.4
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(JUCE)
endif()

# ==============================================================================
# 2. Platform-Specific Plugin Formats
# ==============================================================================
set(SFAL_PLUGIN_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND SFAL_PLUGIN_FORMATS AU)
endif()

# ==============================================================================
# 3. Plugin Target Definition
# ==============================================================================
juce_add_plugin(EvolutionPoly
    COMPANY_NAME                "Signal Forge Audio Labs"
    COMPANY_WEBSITE             "https://sfalabs.digital"
    BUNDLE_ID                   "digital.sfalabs.evolutionpoly"
    PLUGIN_MANUFACTURER_CODE    Sfal
    PLUGIN_CODE                 EvPy

    PRODUCT_NAME                "Evolution Poly"
    FORMATS                     ${SFAL_PLUGIN_FORMATS}

    IS_SYNTH                    TRUE
    NEEDS_MIDI_INPUT            TRUE
    NEEDS_MIDI_OUTPUT           TRUE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD     FALSE
)

# ==============================================================================
# 4. Sources & Include Paths
# ==============================================================================
target_sources(EvolutionPoly
    PRIVATE
        src/PluginProcessor.cpp
        src/PluginProcessor.h
        src/PluginEditor.cpp
        src/PluginEditor.h
        src/dsp/DspUtils.h
        src/dsp/Oscillators.h
        src/dsp/StereoCurtisFilter.h
        src/dsp/MultiTapPingPongDelay.h
        src/dsp/StepSequencer4x16.h
        src/dsp/ModMatrix.h
        src/dsp/SplitLayer.h
        src/dsp/OutputDirt.h
        src/dsp/FactoryPresets.h
        src/dsp/FactoryPresets50.h
        src/dsp/PresetLoader.h
        src/dsp/EvolverVoice.h
        src/ui/EvolverLookAndFeel.h
        src/ui/StereoScope.h
        src/ui/SplitLayerKeyboard.h
        src/ui/LicenseOverlay.h
        src/ui/StandaloneSetupOverlay.h
        src/licensing/SfalLicenseManager.h
)

target_include_directories(EvolutionPoly
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${CMAKE_CURRENT_SOURCE_DIR}/src/dsp
        ${CMAKE_CURRENT_SOURCE_DIR}/src/ui
        ${CMAKE_CURRENT_SOURCE_DIR}/src/licensing
)

# Optional Monocypher 4.x Ed25519 drop-in (third_party/monocypher/monocypher.c/.h)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/third_party/monocypher/monocypher.c")
    target_sources(EvolutionPoly PRIVATE third_party/monocypher/monocypher.c)
    target_include_directories(EvolutionPoly PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/third_party/monocypher)
endif()

# ==============================================================================
# 5. Compile Definitions & Libraries
# ==============================================================================
target_compile_definitions(EvolutionPoly
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_REPORT_JUCE_APP_USAGE=0
)

juce_add_binary_data(EvolutionPolyAssets
    SOURCES
        assets/evolution_poly_faceplate_2x.png
)

target_link_libraries(EvolutionPoly
    PRIVATE
        EvolutionPolyAssets
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

if(UNIX AND NOT APPLE)
    target_compile_definitions(EvolutionPoly
        PRIVATE
            JUCE_ALSA=1
            JUCE_JACK=1
    )
endif()

# Hide internal symbols and strip symbol tables in Release builds
if(MSVC)
    target_link_options(EvolutionPoly PRIVATE $<$<CONFIG:Release>:/OPT:REF /OPT:ICF>)
else()
    target_compile_options(EvolutionPoly PRIVATE
        $<$<CONFIG:Release>:-fvisibility=hidden>
        $<$<AND:$<CONFIG:Release>,$<COMPILE_LANGUAGE:CXX>>:-fvisibility-inlines-hidden>
    )
    if(APPLE)
        add_custom_command(TARGET EvolutionPoly_VST3 POST_BUILD
            COMMAND $<$<CONFIG:Release>:${CMAKE_STRIP}> -x "$<TARGET_FILE:EvolutionPoly_VST3>"
            COMMENT "Stripping local symbols from macOS VST3 binary"
        )
    elseif(UNIX)
        target_link_options(EvolutionPoly PRIVATE $<$<CONFIG:Release>:-Wl,-s>)
    endif()
endif()
