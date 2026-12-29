cmake_minimum_required(VERSION 3.22)
project(TubeSync VERSION 0.1.0)
set(CMAKE_CXX_STANDARD 17)
include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.15 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)
juce_add_plugin(TubeSync PRODUCT_NAME "TUBE-SYNC" COMPANY_NAME "TubeSync"
  PLUGIN_MANUFACTURER_CODE Tsyn PLUGIN_CODE Tsy1 FORMATS VST3
  NEEDS_WEB_BROWSER TRUE NEEDS_WEBVIEW2 TRUE)
juce_add_binary_data(UI SOURCES ui/index.html)
target_sources(TubeSync PRIVATE Source/Plugin.cpp)
target_compile_definitions(TubeSync PUBLIC JUCE_WEB_BROWSER=1 JUCE_USE_CURL=0
  JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(TubeSync PRIVATE UI juce::juce_audio_utils juce::juce_gui_extra
  PUBLIC juce::juce_recommended_config_flags)
