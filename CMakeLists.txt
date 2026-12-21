cmake_minimum_required(VERSION 3.22)
project(IRBlendStudio VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Windows: statische Runtime -> keine VC++-Redistributable nötig
if (MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

# JUCE: entweder lokal (-DJUCE_DIR=C:/pfad/zu/JUCE) oder automatisch von GitHub laden
if (DEFINED JUCE_DIR)
    add_subdirectory(${JUCE_DIR} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.15
        GIT_SHALLOW    TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

juce_add_plugin(IRBlendStudio
    COMPANY_NAME                "Mark Audio"
    PLUGIN_MANUFACTURER_CODE    Mrka
    PLUGIN_CODE                 Irbs
    BUNDLE_ID                   com.markaudio.irblendstudio
    FORMATS                     VST3 Standalone
    PRODUCT_NAME                "IRBlend Studio"
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    VST3_CATEGORIES             Fx)

juce_generate_juce_header(IRBlendStudio)

target_sources(IRBlendStudio PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/IRLibrary.cpp)

target_compile_definitions(IRBlendStudio PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(IRBlendStudio
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_cryptography
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# Optionaler Offline-Test (nicht nötig für den Plugin-Build)
option(IRB_TESTS "Offline-Test bauen" OFF)
if (IRB_TESTS)
    juce_add_console_app(IRBlendTest PRODUCT_NAME "IRBlendTest")
    juce_generate_juce_header(IRBlendTest)
    target_sources(IRBlendTest PRIVATE Tests/OfflineTest.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/IRLibrary.cpp)
    target_compile_definitions(IRBlendTest PRIVATE JUCE_MODAL_LOOPS_PERMITTED=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="IRBlend Studio")
    target_link_libraries(IRBlendTest PRIVATE juce::juce_audio_utils juce::juce_dsp juce::juce_cryptography)
endif()
