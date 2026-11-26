cmake_minimum_required(VERSION 3.22)
project(DungeonRogue VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
if(MSVC)
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

option(DR_BUILD_PLUGIN "Build the JUCE VST3/Standalone plugin" ON)
option(DR_BUILD_TESTS  "Build unit tests" ON)
option(DR_BUILD_CLI    "Build the dr_cli offline renderer" ON)

include(FetchContent)
set(FETCHCONTENT_QUIET ON)

# --- nlohmann/json (MIT)
FetchContent_Declare(nlohmann_json
  GIT_REPOSITORY https://github.com/nlohmann/json.git
  GIT_TAG v3.11.3
  GIT_SHALLOW TRUE)
set(JSON_BuildTests OFF CACHE INTERNAL "")
FetchContent_MakeAvailable(nlohmann_json)

# --- shine fixed-point MP3 encoder (LGPL-2.0), compiled as a separate library
FetchContent_Declare(shine
  GIT_REPOSITORY https://github.com/toots/shine.git
  GIT_TAG 7612c31e21e1fae2241ed86bc59c68d7b8f64e13
  SOURCE_SUBDIR do-not-configure)
FetchContent_MakeAvailable(shine)
file(GLOB SHINE_SOURCES ${shine_SOURCE_DIR}/src/lib/*.c)
add_library(dr_shine STATIC ${SHINE_SOURCES})
target_include_directories(dr_shine PUBLIC ${shine_SOURCE_DIR}/src/lib)
if(MSVC)
  target_compile_options(dr_shine PRIVATE /W0)
else()
  target_compile_options(dr_shine PRIVATE -w)
endif()

# --- Core music engine (no JUCE dependency)
add_library(dr_core STATIC
  Source/Core/MusicTheory.cpp
  Source/Core/Model.cpp
  Source/Core/DungeonSynth.cpp
  Source/Core/Patches.cpp
  Source/Core/Presets.cpp
  Source/Core/Generator.cpp
  Source/Core/Serialization.cpp
  Source/Core/MidiFile.cpp
  Source/Core/Renderer.cpp
  Source/Core/Mixer.cpp
  Source/Core/PresetsMoods.cpp
  Source/Core/PatchesMoods.cpp)
target_include_directories(dr_core PUBLIC Source/Core)
target_link_libraries(dr_core PUBLIC nlohmann_json::nlohmann_json dr_shine)
if(MSVC)
  target_compile_options(dr_core PRIVATE /W3 /utf-8)
  target_compile_definitions(dr_core PRIVATE _USE_MATH_DEFINES NOMINMAX)
else()
  target_compile_options(dr_core PRIVATE -Wall -Wextra -Wno-unused-parameter)
endif()

if(DR_BUILD_CLI)
  add_executable(dr_cli Tools/dr_cli.cpp)
  target_link_libraries(dr_cli PRIVATE dr_core)
endif()

if(DR_BUILD_TESTS)
  enable_testing()
  add_executable(dr_tests Tests/dr_tests.cpp)
  target_link_libraries(dr_tests PRIVATE dr_core)
  add_test(NAME dr_tests COMMAND dr_tests)
endif()

if(DR_BUILD_PLUGIN)
  FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.9
    GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(JUCE)

  juce_add_plugin(DungeonRogue
    COMPANY_NAME "Dungeon Rogue"
    PRODUCT_NAME "Dungeon Rogue"
    BUNDLE_ID "com.dungeonrogue.plugin"
    PLUGIN_MANUFACTURER_CODE Drgu
    PLUGIN_CODE Drog
    FORMATS VST3 Standalone
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Instrument Generator
    MICROPHONE_PERMISSION_ENABLED FALSE)

  juce_generate_juce_header(DungeonRogue)

  target_sources(DungeonRogue PRIVATE
    Source/Plugin/PluginProcessor.cpp
    Source/Plugin/PluginEditor.cpp
    Source/Plugin/Theme.cpp
    Source/Plugin/PianoRoll.cpp
    Source/Plugin/TrackComponent.cpp
    Source/Plugin/HeaderBar.cpp
    Source/Plugin/PatternTab.cpp
    Source/Plugin/SynthTab.cpp
    Source/Plugin/SettingsTab.cpp
    Source/Plugin/ExportUtils.cpp
    Source/Plugin/MixerTab.cpp)
  target_include_directories(DungeonRogue PRIVATE Source/Core Source/Plugin)

  target_compile_definitions(DungeonRogue PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_PLUGINHOST_VST3=1
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_STRICT_REFCOUNTEDPOINTER=1)

  target_link_libraries(DungeonRogue PRIVATE
      dr_core
      juce::juce_audio_utils
      juce::juce_audio_processors
      juce::juce_dsp
    PUBLIC
      juce::juce_recommended_config_flags
      juce::juce_recommended_lto_flags
      juce::juce_recommended_warning_flags)
  if(MSVC)
    target_compile_options(DungeonRogue PRIVATE /utf-8)
  endif()
endif()

if(DR_BUILD_PLUGIN AND DR_BUILD_TESTS)
  # Headless host test that drives the real AudioProcessor (links the plugin's shared code).
  add_executable(dr_plugin_tests Tests/plugin_tests.cpp)
  target_link_libraries(dr_plugin_tests PRIVATE DungeonRogue dr_core)
  target_include_directories(dr_plugin_tests PRIVATE
    $<TARGET_PROPERTY:DungeonRogue,INCLUDE_DIRECTORIES>)
  target_compile_definitions(dr_plugin_tests PRIVATE
    $<TARGET_PROPERTY:DungeonRogue,COMPILE_DEFINITIONS>)
  if(MSVC)
    target_compile_options(dr_plugin_tests PRIVATE /utf-8)
  endif()
endif()
