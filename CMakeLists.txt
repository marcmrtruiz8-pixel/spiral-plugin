cmake_minimum_required(VERSION 3.22)

# macOS universal binary (Apple Silicon + Intel), runs on macOS 11 and later.
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")

file(STRINGS VERSION SPIRAL_VERSION LIMIT_COUNT 1)
project(Spiral VERSION ${SPIRAL_VERSION} LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.18-security
    GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

if(APPLE)
    set(SPIRAL_FORMATS AU VST3)
else()
    set(SPIRAL_FORMATS VST3)   # only used for local compile checks
endif()

juce_add_plugin(Spiral
    COMPANY_NAME "Spiral"
    BUNDLE_ID "com.marc.spiral"
    PLUGIN_MANUFACTURER_CODE Marc
    PLUGIN_CODE Sprl
    FORMATS ${SPIRAL_FORMATS}
    PRODUCT_NAME "Spiral"
    DESCRIPTION "Spiral delay effect"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    AU_MAIN_TYPE kAudioUnitType_Effect
    VST3_CATEGORIES Fx Delay
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(Spiral PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/Presets.cpp
    Source/UI/Widgets.cpp)

# Michroma + Manrope (SIL Open Font License), embedded in the plugin
juce_add_binary_data(SpiralBinaryData SOURCES
    Resources/fonts/Michroma-Regular.ttf
    Resources/fonts/Manrope-Regular.ttf
    Resources/fonts/Manrope-SemiBold.ttf
    Resources/fonts/Manrope-Bold.ttf)

target_compile_definitions(Spiral PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(Spiral
    PRIVATE
        SpiralBinaryData
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
