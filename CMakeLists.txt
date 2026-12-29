cmake_minimum_required(VERSION 3.22)
project(ReverbVazz VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)
juce_add_plugin(ReverbVazz COMPANY_NAME "VAZZ" PLUGIN_MANUFACTURER_CODE Vazz PLUGIN_CODE Rvbz
    FORMATS VST3 PRODUCT_NAME "Reverb VAZZ" VST3_CATEGORIES Fx Reverb)
juce_add_binary_data(VazzAssets SOURCES Resources/bg.png)
target_sources(ReverbVazz PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp
    Source/PresetManager.cpp Source/DSP/ReverbEngine.cpp)
target_compile_definitions(ReverbVazz PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(ReverbVazz PRIVATE VazzAssets juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)
