cmake_minimum_required(VERSION 3.22)
project(TreacleVocalChain VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
if(MSVC)
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

option(TREACLE_BUILD_PLUGIN "Build the VST3 / Standalone plugin" ON)
option(TREACLE_BUILD_TESTS  "Build the DSP test executable" ON)

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/third_party/JUCE/CMakeLists.txt")
  add_subdirectory(third_party/JUCE)
else()
  include(FetchContent)
  FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.8 GIT_SHALLOW ON)
  FetchContent_MakeAvailable(JUCE)
endif()

if(TREACLE_BUILD_PLUGIN)
  juce_add_plugin(Treacle
    COMPANY_NAME "Independent"
    PLUGIN_MANUFACTURER_CODE Indp
    PLUGIN_CODE Tcl1
    FORMATS VST3 Standalone
    PRODUCT_NAME "Treacle Vocal Chain"
    DESCRIPTION "12-module vocal chain rack"
    VST3_CATEGORIES Fx
    IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)
  juce_generate_juce_header(Treacle)
  target_sources(Treacle PRIVATE
    Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/Presets.cpp)
  target_compile_definitions(Treacle PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0 JUCE_REPORT_APP_USAGE=0)
  target_link_libraries(Treacle PRIVATE
    juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)
endif()

if(TREACLE_BUILD_TESTS)
  add_executable(treacle_dsp_test tests/dsp_test.cpp)
  target_include_directories(treacle_dsp_test PRIVATE Source)
  target_compile_definitions(treacle_dsp_test PRIVATE JUCE_USE_CURL=0 JUCE_WEB_BROWSER=0)
  target_link_libraries(treacle_dsp_test PRIVATE juce::juce_core juce::juce_recommended_config_flags)
endif()
