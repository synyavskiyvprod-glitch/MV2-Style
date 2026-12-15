cmake_minimum_required(VERSION 3.22)

# Статический рантайм Visual C++: плагину не нужны доустановки на чужих компьютерах
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
if(APPLE)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "")
endif()

project(MV2Style VERSION 1.0.0)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 70ab2dbca5af5768dea1c1c2de71cff9f74e7c85)   # версия JUCE, на которой код проверен
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(MV2Style
    COMPANY_NAME "Claudik"
    PLUGIN_MANUFACTURER_CODE Clau
    PLUGIN_CODE MvSt
    FORMATS VST3
    VST3_CATEGORIES Fx Dynamics
    PRODUCT_NAME "MV-2 Style"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(MV2Style PRIVATE
    Source/GainComputer.h
    Source/PluginProcessor.h Source/PluginProcessor.cpp
    Source/GuiComponents.h
    Source/PluginEditor.h Source/PluginEditor.cpp)

target_compile_definitions(MV2Style PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(MV2Style
    PRIVATE juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
