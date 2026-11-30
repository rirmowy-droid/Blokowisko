cmake_minimum_required(VERSION 3.22)

project(Blokowisko VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

# JUCE: ./JUCE jesli jest (CI klonuje go tam), w przeciwnym razie pobierz.
set(BLOK_JUCE_TAG "8.0.15" CACHE STRING "JUCE git tag")
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/JUCE/CMakeLists.txt")
    add_subdirectory(JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        ${BLOK_JUCE_TAG}
        GIT_SHALLOW    TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

juce_add_plugin(Blokowisko
    COMPANY_NAME                "Custom"
    IS_SYNTH                    TRUE
    NEEDS_MIDI_INPUT            TRUE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    PLUGIN_MANUFACTURER_CODE    Cust
    PLUGIN_CODE                 Blok
    FORMATS                     VST3 Standalone
    VST3_CATEGORIES             Instrument Drum
    PRODUCT_NAME                "Blokowisko"
    BUNDLE_ID                   "com.custom.blokowisko")

target_sources(Blokowisko
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp)

target_include_directories(Blokowisko PRIVATE Source)
target_compile_definitions(Blokowisko
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0)
if(MSVC)
    target_compile_options(Blokowisko PRIVATE /utf-8)
endif()
target_link_libraries(Blokowisko
    PRIVATE
        juce::juce_audio_utils
        juce::juce_audio_formats
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# ------------------------------------------------------------------ Blokowisko FX
juce_add_plugin(BlokowiskoFX
    COMPANY_NAME                "Custom"
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    PLUGIN_MANUFACTURER_CODE    Cust
    PLUGIN_CODE                 BlFx
    FORMATS                     VST3 Standalone
    VST3_CATEGORIES             Fx
    PRODUCT_NAME                "Blokowisko FX"
    BUNDLE_ID                   "com.custom.blokowiskofx")

target_sources(BlokowiskoFX
    PRIVATE
        Source/FX/FxProcessor.cpp
        Source/FX/FxEditor.cpp)

target_include_directories(BlokowiskoFX PRIVATE Source)
target_compile_definitions(BlokowiskoFX
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0)
if(MSVC)
    target_compile_options(BlokowiskoFX PRIVATE /utf-8)
endif()
target_link_libraries(BlokowiskoFX
    PRIVATE
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# ------------------------------------------------------------------ Blokowisko Synth
juce_add_plugin(BlokowiskoSynth
    COMPANY_NAME                "Custom"
    IS_SYNTH                    TRUE
    NEEDS_MIDI_INPUT            TRUE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    PLUGIN_MANUFACTURER_CODE    Cust
    PLUGIN_CODE                 BlSy
    FORMATS                     VST3 Standalone
    VST3_CATEGORIES             Instrument Synth
    PRODUCT_NAME                "Blokowisko Synth"
    BUNDLE_ID                   "com.custom.blokowiskosynth")

target_sources(BlokowiskoSynth
    PRIVATE
        Source/Synth/SynthProcessor.cpp
        Source/Synth/SynthEditor.cpp)

target_include_directories(BlokowiskoSynth PRIVATE Source)
target_compile_definitions(BlokowiskoSynth
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0)
if(MSVC)
    target_compile_options(BlokowiskoSynth PRIVATE /utf-8)
endif()
target_link_libraries(BlokowiskoSynth
    PRIVATE
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
