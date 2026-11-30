# Polaris - a polyphonic synthesizer of 4, 6 or 8 voice cards modelled on the circuit of the polyphonic keyboard of
# 1979 (two VCOs, a two-pole filter, two envelopes and a VCA a voice), on the voice of Expanse and the engine of Vital
# (VST3 + standalone), JUCE 8.
# Build: build.cmd (Windows, Visual Studio 2026, from a mapped drive: JUCE tools dislike Cyrillic paths).
cmake_minimum_required(VERSION 3.22)

project(Polaris VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set_property(GLOBAL PROPERTY USE_FOLDERS YES)

# JUCE lives once in Code\Libraries for all the plugins; build.cmd maps that folder to a drive letter and passes it here.
set(OVK_LIBRARIES "${CMAKE_SOURCE_DIR}/../../Libraries" CACHE PATH "Code\\Libraries: JUCE")
add_subdirectory(${OVK_LIBRARIES}/JUCE ${CMAKE_BINARY_DIR}/JUCE)

# The window's fonts: PolarisPanel for the lettering (drawn by tools/FontMaker) and Afterglow for the display
# (a copy of Code\Libraries\PluginDesign\Afterglow)
file(GLOB POLARIS_FONTS CONFIGURE_DEPENDS fonts/*.ttf)
juce_add_binary_data(PolarisFonts HEADER_NAME PolarisFonts.h NAMESPACE polarisfonts SOURCES ${POLARIS_FONTS})

# What the plugin carries: the factory banks (data/banks), written to Documents\Polaris\Banks when their files are
# missing or come from an older issue (Code\Libraries\PresetMenu)
file(GLOB POLARIS_BANKS CONFIGURE_DEPENDS data/banks/*.polarisbank)
juce_add_binary_data(PolarisBanks HEADER_NAME PolarisBanks.h NAMESPACE polarisbanks SOURCES ${POLARIS_BANKS})

# The libraries the synths of the line share, one copy each in Code\Libraries: the ARP tab, the presets' memory and
# the PRESETS tab, the look made of pictures
add_subdirectory(${OVK_LIBRARIES}/Arpeggiator ${CMAKE_BINARY_DIR}/Arpeggiator)
add_subdirectory(${OVK_LIBRARIES}/PresetMenu ${CMAKE_BINARY_DIR}/PresetMenu)
add_subdirectory(${OVK_LIBRARIES}/SkinLibrary ${CMAKE_BINARY_DIR}/SkinLibrary)

# Code shared by the plugin and the test program:
#   src/vital         what is taken from Vital: the processor framework, the voice handler, the smoothed values, the
#                     decimator
#   src/engine        the instrument's circuits laid over it: the voice card (VCOs, mixer, VCF, envelopes, VCA), the
#                     control board (LFO, S/H, noise, the modulation's depths), the mother board (pans, output)
#   src/plugin        the plugin: parameters, the memory's form, the processor
#   src/ui            the window
file(GLOB_RECURSE POLARIS_SOURCES CONFIGURE_DEPENDS src/*.cpp)
list(REMOVE_ITEM POLARIS_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/src/plugin/plugin_entry.cpp)

set(POLARIS_DEFINES
    POLARIS_VERSION="${PROJECT_VERSION}"
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    # No Direct2D inside the plugin (a patch in Code/Libraries/JUCE, see JUCE-patches.md there): a Direct3D device costs
    # about 50 MB for as long as the plugin's file is loaded
    OVK_NO_DIRECT2D=1)
if(MSVC)
    # MSVC doesn't announce SSE2 on x64; Vital's SIMD code looks for __SSE2__ (gcc and clang define it themselves)
    list(APPEND POLARIS_DEFINES __SSE2__=1 _ENABLE_EXTENDED_ALIGNED_STORAGE)
endif()

set(POLARIS_MODULES
    juce::juce_audio_basics juce::juce_audio_formats juce::juce_audio_processors juce::juce_audio_utils juce::juce_core
    juce::juce_data_structures juce::juce_events juce::juce_graphics juce::juce_gui_basics)

function(polaris_common target)
    target_sources(${target} PRIVATE ${POLARIS_SOURCES})
    target_include_directories(${target} PRIVATE src)
    target_compile_definitions(${target} PRIVATE ${POLARIS_DEFINES})
    target_link_libraries(${target} PRIVATE ${POLARIS_MODULES} PolarisBanks PolarisFonts Arpeggiator PresetMenu SkinLibrary
        juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)
    if(MSVC)
        # /fp:fast as Vital is built: its filters and fast maths are written for it
        target_compile_options(${target} PRIVATE /MP /fp:fast /bigobj /W3 /wd4100 /wd4244 /wd4267 /wd4305)
    endif()
endfunction()

# The plugin: a VST3 instrument, a standalone app and, on macOS, an Audio Unit; stereo out, no audio input.
set(POLARIS_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND POLARIS_FORMATS AU)
endif()
juce_add_plugin(Polaris
    PRODUCT_NAME "Polaris"
    COMPANY_NAME "AkaTorich"
    BUNDLE_ID "com.ovk.polaris"
    PLUGIN_MANUFACTURER_CODE Ovkx
    PLUGIN_CODE Plrs
    FORMATS ${POLARIS_FORMATS}
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES Instrument Synth
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    COPY_PLUGIN_AFTER_BUILD FALSE)
target_sources(Polaris PRIVATE src/plugin/plugin_entry.cpp)
polaris_common(Polaris)

# Sound and window checks without a DAW
file(GLOB POLARIS_TESTS CONFIGURE_DEPENDS tests/*.cpp)
juce_add_console_app(PolarisTest PRODUCT_NAME "PolarisTest")
target_sources(PolarisTest PRIVATE ${POLARIS_TESTS})
target_compile_definitions(PolarisTest PRIVATE JUCE_STANDALONE_APPLICATION=1 JUCE_MODAL_LOOPS_PERMITTED=1)
polaris_common(PolarisTest)
if(MSVC)
    # symbols for the test program: a crash in it shows its place
    target_compile_options(PolarisTest PRIVATE /Zi)
    target_link_options(PolarisTest PRIVATE /DEBUG)
endif()
