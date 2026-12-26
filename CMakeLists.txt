cmake_minimum_required(VERSION 3.22)
project(Css2000 VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Windows: link the C++ runtime statically, so the plugin loads without the
# Visual C++ Redistributable being installed.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version")
if(APPLE AND NOT CMAKE_OSX_ARCHITECTURES)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)   # universal binary
endif()

# JUCE is downloaded automatically at configure time.
# To use a local checkout instead: cmake -DCSS_JUCE_PATH=/path/to/JUCE ..
set(CSS_JUCE_PATH "" CACHE PATH "Optional local JUCE checkout")
if(CSS_JUCE_PATH)
    add_subdirectory(${CSS_JUCE_PATH} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.4
        GIT_SHALLOW    ON)
    FetchContent_MakeAvailable(JUCE)
endif()

# CLAP: JUCE does not build this format itself, so the clap-juce-extensions (MIT) add it.
include(FetchContent)
FetchContent_Declare(clap-juce-extensions
    GIT_REPOSITORY https://github.com/free-audio/clap-juce-extensions.git
    GIT_TAG        1a1f724153f7fe9960804b045d8d708f3eb29ac3)
FetchContent_MakeAvailable(clap-juce-extensions)

juce_add_plugin(Css2000
    COMPANY_NAME            "thisismade"
    BUNDLE_ID               "de.thisismade.css2000"
    PLUGIN_MANUFACTURER_CODE Tism
    PLUGIN_CODE             Cs20
    PRODUCT_NAME            "thisismade CSS 2000"   # file name: "thisismade CSS 2000.vst3"
    PLUGIN_NAME             "thisismade CSS 2000"
    FORMATS                 VST3 AU
    IS_SYNTH                FALSE
    NEEDS_MIDI_INPUT        FALSE
    NEEDS_MIDI_OUTPUT       FALSE
    IS_MIDI_EFFECT          FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES         Fx "Channel Strip" EQ Dynamics
    AU_MAIN_TYPE            kAudioUnitType_Effect
    COPY_PLUGIN_AFTER_BUILD FALSE)

# Embedded font (Inter, SIL Open Font License, see Resources/fonts/Inter-LICENSE.txt)
juce_add_binary_data(CssFonts SOURCES
    Resources/fonts/Inter-Light.otf
    Resources/fonts/Inter-Regular.otf
    Resources/fonts/Inter-Medium.otf)

target_sources(Css2000 PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_include_directories(Css2000 PRIVATE Source)

target_compile_definitions(Css2000 PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

# Linux build without the optional X11 extension / audio-device dev packages
# (cursors, XRandR/Xinerama screen info, XRender, ALSA/JACK). Plugin works the same in a host.
option(THISISMADE_MINIMAL_LINUX_DEPS "Build on Linux without optional X11/ALSA dev headers" OFF)
if(THISISMADE_MINIMAL_LINUX_DEPS)
    target_compile_definitions(Css2000 PUBLIC
        JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0 JUCE_USE_XRENDER=0
        JUCE_ALSA=0 JUCE_JACK=0)
endif()

target_link_libraries(Css2000
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
        CssFonts
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# Adds the target Css2000_CLAP -> build/Css2000_artefacts/Release/CLAP/thisismade CSS 2000.clap
clap_juce_extensions_plugin(TARGET Css2000
    CLAP_ID "de.thisismade.css2000"
    CLAP_FEATURES audio-effect equalizer compressor filter mixing stereo mono
    CLAP_MANUAL_URL "https://github.com/zc7ryr6ms4-eng/thisismade-CSS-2000"
    CLAP_SUPPORT_URL "https://github.com/zc7ryr6ms4-eng/thisismade-CSS-2000")

# Messungen am Klangteil (ohne JUCE)
add_executable(dsp_test tests/dsp_test.cpp)

# Prueft das ganze Plugin ohne DAW und zeichnet das Vorschaubild
juce_add_console_app(plugin_test PRODUCT_NAME "plugin_test")
target_sources(plugin_test PRIVATE tests/plugin_test.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_definitions(plugin_test PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
    $<$<BOOL:${THISISMADE_MINIMAL_LINUX_DEPS}>:JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0 JUCE_USE_XRENDER=0>)
target_link_libraries(plugin_test PRIVATE juce::juce_audio_processors juce::juce_dsp CssFonts juce::juce_recommended_config_flags)
