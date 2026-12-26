cmake_minimum_required(VERSION 3.22)
project(SONIVEXNative VERSION 0.1.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
option(SONIVEX_FETCH_JUCE "Fetch the pinned JUCE source during native configuration" ON)
set(SONIVEX_JUCE_SOURCE_DIR "" CACHE PATH "Existing JUCE source directory, when not fetching")
if(SONIVEX_FETCH_JUCE)
    include(FetchContent)
    FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.6 GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
else()
    if(SONIVEX_JUCE_SOURCE_DIR)
        add_subdirectory("${SONIVEX_JUCE_SOURCE_DIR}" "${CMAKE_BINARY_DIR}/JUCE")
    else()
        find_package(JUCE 8 CONFIG REQUIRED)
    endif()
endif()

juce_add_binary_data(SONIVEXReferenceData
    NAMESPACE SONIVEXReference
    HEADER_NAME SONIVEXReferenceData.h
    SOURCES Assets/Reference/sonivex-ui-reference.jpg
)

juce_add_plugin(SONIVEXPlugin
    COMPANY_NAME "SONIVEX Audio Labs"
    BUNDLE_ID "com.sonivex.ultimatevocalsuite"
    PLUGIN_MANUFACTURER_CODE Snvx
    PLUGIN_CODE Sxvs
    PRODUCT_NAME "SONIVEX"
    DESCRIPTION "SONIVEX vocal mixing development build"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    FORMATS VST3
    VST3_CATEGORIES Fx
)
juce_generate_juce_header(SONIVEXPlugin)
target_sources(SONIVEXPlugin PRIVATE Source/PluginProcessor.cpp Source/PluginProcessor.h Source/PluginEditor.cpp Source/PluginEditor.h)
target_compile_definitions(SONIVEXPlugin PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
target_link_libraries(SONIVEXPlugin
    PRIVATE SONIVEXReferenceData juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags
    PRIVATE juce::juce_recommended_warning_flags
)
