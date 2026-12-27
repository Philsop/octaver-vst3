cmake_minimum_required(VERSION 3.22)
project(OctaverVST3 VERSION 1.0.0 LANGUAGES C CXX)

option(OCTAVER_BUILD_PLUGIN "Build the VST3 plugin" ON)
option(OCTAVER_BUILD_TESTS "Build DSP tests" ON)

add_library(octaver_dsp STATIC Source/OctaverDsp.cpp)
target_include_directories(octaver_dsp PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/Source)
target_compile_features(octaver_dsp PUBLIC cxx_std_17)

if(OCTAVER_BUILD_TESTS)
    enable_testing()
    add_executable(octaver_dsp_tests tests/DspTests.cpp)
    target_link_libraries(octaver_dsp_tests PRIVATE octaver_dsp)
    add_test(NAME octaver_dsp_tests COMMAND octaver_dsp_tests)
endif()

if(OCTAVER_BUILD_PLUGIN)
    add_compile_definitions(JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    include(FetchContent)
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.6
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(JUCE)

    juce_add_plugin(OctaverVST3
        COMPANY_NAME "octaver-vst3"
        BUNDLE_ID "com.octaver.vst3"
        PLUGIN_MANUFACTURER_CODE Oxav
        PLUGIN_CODE Oct3
        FORMATS VST3
        PRODUCT_NAME "Octaver"
        IS_SYNTH FALSE
        NEEDS_MIDI_INPUT FALSE
        NEEDS_MIDI_OUTPUT FALSE
        IS_MIDI_MASTER FALSE
    )

    juce_generate_juce_header(OctaverVST3)

    target_sources(OctaverVST3 PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
    )
    target_link_libraries(OctaverVST3 PRIVATE
        octaver_dsp
        juce::juce_audio_utils
        juce::juce_dsp
    )
endif()
