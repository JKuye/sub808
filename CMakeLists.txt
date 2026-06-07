cmake_minimum_required(VERSION 3.22)

project(SUB808 VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Use local JUCE from existing build (avoids network requirement)
# To use a specific version, set JUCE_PATH or run: cmake .. -DJUCE_PATH=/path/to/JUCE
if(NOT DEFINED JUCE_PATH)
    set(JUCE_PATH "/Users/jessekuye/Downloads/MultiFX/build/_deps/juce-src")
endif()

if(EXISTS "${JUCE_PATH}/CMakeLists.txt")
    add_subdirectory("${JUCE_PATH}" "${CMAKE_BINARY_DIR}/juce_build" EXCLUDE_FROM_ALL)
else()
    include(FetchContent)
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        7.0.9
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(JUCE)
endif()

# Collect all source files
set(SOURCES
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/Audio/SamplePlayer.cpp
    Source/Audio/PitchEnvelope.cpp
    Source/Audio/MorphEngine.cpp
    Source/Audio/DriveProcessor.cpp
    Source/FX/FXGraph.cpp
    Source/FX/MSEqNode.cpp
    Source/FX/ChorusNode.cpp
    Source/FX/HaasNode.cpp
    Source/FX/TransientNode.cpp
    Source/FX/CompNode.cpp
    Source/FX/BitcrusherNode.cpp
    Source/FX/RingModNode.cpp
    Source/FX/TremoloNode.cpp
    Source/FX/LimiterNode.cpp
    Source/UI/CustomKnob.cpp
    Source/UI/ShellComponent.cpp
    Source/UI/HeaderComponent.cpp
    Source/UI/WaveformDisplay.cpp
    Source/UI/LeftPanel.cpp
    Source/UI/PitchEnvelopeSection.cpp
    Source/UI/DriveSection.cpp
    Source/UI/FXChainStrip.cpp
    Source/UI/BottomBar.cpp
)

juce_add_plugin(SUB808
    COMPANY_NAME                "SUB808"
    COMPANY_WEBSITE             ""
    COMPANY_EMAIL               ""
    IS_SYNTH                    TRUE
    NEEDS_MIDI_INPUT            TRUE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD     TRUE
    PLUGIN_MANUFACTURER_CODE    Sub8
    PLUGIN_CODE                 S808
    FORMATS                     VST3 AU Standalone
    PRODUCT_NAME                "SUB-808"
    BUNDLE_ID                   "com.sub808.plugin"
    PLUGIN_MANUFACTURER_CODE    Sub8
    VST3_CATEGORIES             "Instrument|Synth"
    AU_MAIN_TYPE                "kAudioUnitType_MusicDevice"
    JUCE_VST3_CAN_REPLACE_VST2  FALSE
    DESCRIPTION                 "808 Bass Sampler"
)

# Embed fonts as binary data
juce_add_binary_data(SUB808_BinaryData
    HEADER_NAME  BinaryData.h
    NAMESPACE    BinaryData
    SOURCES
        Assets/Fonts/Orbitron-Regular.ttf
        Assets/Fonts/Orbitron-Medium.ttf
        Assets/Fonts/Orbitron-Bold.ttf
        Assets/Fonts/Orbitron-Black.ttf
)

juce_generate_juce_header(SUB808)

target_sources(SUB808 PRIVATE ${SOURCES})

target_include_directories(SUB808 PRIVATE Source)

target_compile_definitions(SUB808
    PUBLIC
        JUCE_DISPLAY_SPLASH_SCREEN=0
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_APPLICATION_NAME_STRING="$<TARGET_PROPERTY:SUB808,JUCE_PRODUCT_NAME>"
        JUCE_APPLICATION_VERSION_STRING="$<TARGET_PROPERTY:SUB808,JUCE_VERSION>"
)

target_link_libraries(SUB808
    PRIVATE
        SUB808_BinaryData
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_audio_plugin_client
        juce::juce_dsp
        juce::juce_gui_basics
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
