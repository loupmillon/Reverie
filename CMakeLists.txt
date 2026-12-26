cmake_minimum_required(VERSION 3.22)
project(Reverie VERSION 1.4.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>") # pas de redistribuable VC++

if(MSVC)
    add_compile_options("$<$<COMPILE_LANGUAGE:C,CXX>:/utf-8>") # accents dans les sources
endif()

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.9
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(Reverie
    PRODUCT_NAME "Reverie"
    COMPANY_NAME "lumaa"
    PLUGIN_MANUFACTURER_CODE Lmaa
    PLUGIN_CODE Rvri
    FORMATS VST3
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    VST3_CATEGORIES Instrument Synth)

juce_add_binary_data(ReverieAssets SOURCES
    Assets/panel.jpg Assets/ivory.png Assets/black.png Assets/global.png Assets/micro.png Assets/lever.png Assets/tip.png
    Assets/oct_up.png Assets/oct_dn.png Assets/off_up.png Assets/off_dn.png
    Assets/HankenGrotesk-400.ttf Assets/HankenGrotesk-500.ttf)
set_target_properties(ReverieAssets PROPERTIES POSITION_INDEPENDENT_CODE ON)

juce_generate_juce_header(Reverie)
target_sources(Reverie PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_include_directories(Reverie PUBLIC Source)
target_compile_definitions(Reverie PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_VST3_EMULATE_MIDI_CC_WITH_PARAMETERS=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(Reverie
    PRIVATE juce::juce_audio_utils ReverieAssets
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags juce::juce_recommended_lto_flags)

enable_testing()
add_executable(ReverieDspTests Tests/DspTests.cpp)
target_include_directories(ReverieDspTests PRIVATE Source)
add_test(NAME dsp COMMAND ReverieDspTests)

juce_add_console_app(ReveriePluginTests)
juce_generate_juce_header(ReveriePluginTests)
target_sources(ReveriePluginTests PRIVATE Tests/PluginTests.cpp)
target_compile_definitions(ReveriePluginTests PRIVATE JUCE_MODAL_LOOPS_PERMITTED=1)
target_link_libraries(ReveriePluginTests PRIVATE Reverie ReverieAssets juce::juce_audio_utils)
add_test(NAME plugin COMMAND ReveriePluginTests)
