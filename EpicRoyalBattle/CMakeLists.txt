cmake_minimum_required(VERSION 3.22)

project(EpicRoyalBattle VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

if (MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

option(ERB_BUILD_PLUGIN "Build the VST3 / AU + Standalone plugin" ON)
option(ERB_BUILD_RENDER_TOOL "Build the headless render / self-test tool" OFF)

if (APPLE)
    if (NOT CMAKE_OSX_ARCHITECTURES)
        set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
    endif()
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "")
endif()

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

# ---------------------------------------------------------------- shine (MP3 encoder)
add_library(erb_shine STATIC
    ThirdParty/shine/bitstream.c ThirdParty/shine/huffman.c ThirdParty/shine/l3bitstream.c ThirdParty/shine/l3loop.c
    ThirdParty/shine/l3mdct.c ThirdParty/shine/l3subband.c ThirdParty/shine/layer3.c ThirdParty/shine/reservoir.c ThirdParty/shine/tables.c)
target_include_directories(erb_shine PUBLIC ThirdParty/shine)
if (MSVC)
    target_compile_options(erb_shine PRIVATE /W0)
    target_compile_definitions(erb_shine PRIVATE _CRT_SECURE_NO_WARNINGS)
else()
    target_compile_options(erb_shine PRIVATE -w)
endif()

# ---------------------------------------------------------------- the recorded instruments (FluidR3 GM, MIT licence)
file(GLOB ERB_SAMPLES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/Samples/*.mp3)
juce_add_binary_data(ErbSamples NAMESPACE BinaryData HEADER_NAME BinaryData.h SOURCES ${ERB_SAMPLES})

set(ERB_ENGINE_SOURCES Source/Song.cpp Source/Engine.cpp Source/Mp3Writer.cpp)
set(ERB_DEFS JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_USE_MP3AUDIOFORMAT=1 JUCE_DISPLAY_SPLASH_SCREEN=0 JUCE_REPORT_APP_USAGE=0)

if (ERB_BUILD_PLUGIN)
    set(ERB_FORMATS VST3 Standalone)
    if (APPLE)
        list(APPEND ERB_FORMATS AU)
    endif()
    juce_add_plugin(EpicRoyalBattle
        VERSION ${PROJECT_VERSION}
        COMPANY_NAME "Epic Royal Battle"
        PRODUCT_NAME "Epic Royal Battle"
        BUNDLE_ID "com.epicroyalbattle.epicroyalbattle"
        PLUGIN_MANUFACTURER_CODE Erbt
        PLUGIN_CODE Erb1
        FORMATS ${ERB_FORMATS}
        IS_SYNTH TRUE
        NEEDS_MIDI_INPUT TRUE
        NEEDS_MIDI_OUTPUT TRUE
        IS_MIDI_EFFECT FALSE
        EDITOR_WANTS_KEYBOARD_FOCUS FALSE
        COPY_PLUGIN_AFTER_BUILD FALSE
        VST3_CATEGORIES Instrument Generator
        AU_MAIN_TYPE kAudioUnitType_MusicDevice
        DESCRIPTION "Royal fanfare and battle music generator for brass, strings and timpani")
    target_sources(EpicRoyalBattle PRIVATE ${ERB_ENGINE_SOURCES} Source/PluginProcessor.cpp Source/PluginEditor.cpp)
    target_include_directories(EpicRoyalBattle PRIVATE Source)
    target_compile_definitions(EpicRoyalBattle PUBLIC ${ERB_DEFS} JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_STANDALONE_FILTER_WINDOW_USE_KIOSK_MODE=0)
    target_link_libraries(EpicRoyalBattle
        PRIVATE ErbSamples erb_shine juce::juce_audio_utils juce::juce_audio_processors juce::juce_audio_formats
        PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)
endif()

if (ERB_BUILD_RENDER_TOOL)
    juce_add_console_app(ErbRender PRODUCT_NAME "ErbRender")
    target_sources(ErbRender PRIVATE ${ERB_ENGINE_SOURCES} Tools/ErbRender.cpp)
    target_include_directories(ErbRender PRIVATE Source)
    target_compile_definitions(ErbRender PRIVATE ${ERB_DEFS} JUCE_STANDALONE_APPLICATION=1)
    target_link_libraries(ErbRender
        PRIVATE ErbSamples erb_shine juce::juce_audio_formats juce::juce_audio_basics juce::juce_core
        PUBLIC juce::juce_recommended_config_flags)
endif()
