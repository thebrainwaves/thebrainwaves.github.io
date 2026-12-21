cmake_minimum_required(VERSION 3.22)
project(PulseFold VERSION 1.2.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    add_compile_options(/utf-8 /bigobj)
endif()

set(JUCE_DIR "" CACHE PATH "JUCE 8.0.8 source directory (optional for offline builds)")
if(JUCE_DIR)
    add_subdirectory("${JUCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/JUCE")
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.8
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

set(bh3_formats VST3 Standalone)
if(APPLE)
    list(APPEND bh3_formats AU)
endif()

juce_add_plugin(PulseFold
    COMPANY_NAME "Brainhertz"
    BUNDLE_ID "com.brainhertz.bh3"
    PLUGIN_MANUFACTURER_CODE BrHz
    PLUGIN_CODE Bh03
    PRODUCT_NAME "BH_3"
    FORMATS ${bh3_formats}
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    VST3_CATEGORIES Instrument Synth
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(PulseFold PRIVATE Processor.cpp Editor.cpp)
target_compile_definitions(PulseFold PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(PulseFold
    PRIVATE juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags)

# Local offline verification is optional. It links the same processor and editor
# objects as the actual plug-in and does not compile a second copy of JUCE.
if((MSVC OR APPLE) AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../verify.cpp")
    add_executable(verifySynth EXCLUDE_FROM_ALL ../verify.cpp)
    target_link_libraries(verifySynth PRIVATE PulseFold)
    target_include_directories(verifySynth PRIVATE "$<TARGET_PROPERTY:PulseFold,INCLUDE_DIRECTORIES>")
    target_compile_definitions(verifySynth PRIVATE JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1)
    if(MSVC)
        target_link_options(verifySynth PRIVATE /STACK:8388608)
    endif()
endif()


