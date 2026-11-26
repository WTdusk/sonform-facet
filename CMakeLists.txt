cmake_minimum_required(VERSION 3.22)
project(SONFORMFacet VERSION 0.2.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)

set(string_spec "${CMAKE_CURRENT_SOURCE_DIR}/data/EXL110-10-46.json")
file(READ "${string_spec}" spec)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${string_spec}")
set(rows "")
foreach(i RANGE 0 5)
    foreach(field midi gauge_in tension_lbf)
        string(JSON ${field} GET "${spec}" strings ${i} ${field})
    endforeach()
    string(APPEND rows "{${midi}, ${gauge_in}, ${tension_lbf}},\n")
endforeach()
configure_file(StringSet.h.in StringSet.h @ONLY)

add_library(GuitarDSP INTERFACE)
target_include_directories(GuitarDSP INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}")

enable_testing()
add_executable(GuitarChecks Checks.cpp)
target_link_libraries(GuitarChecks PRIVATE GuitarDSP)
add_test(NAME guitar_dsp COMMAND GuitarChecks)

option(GUITAR_PLUGIN "Build SONFORM Facet as VST3 and Standalone" ON)
if(GUITAR_PLUGIN)
    add_subdirectory(JUCE-9.0.2 juce EXCLUDE_FROM_ALL)
    juce_add_plugin(TelecasterFACGCE COMPANY_NAME "SONFORM"
        BUNDLE_ID com.sonform.telecasterfacgce PLUGIN_MANUFACTURER_CODE Hpmd PLUGIN_CODE Tfac
        PRODUCT_NAME "SONFORM Facet" PLUGIN_NAME "SONFORM: Facet" FORMATS VST3 Standalone
        IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE COPY_PLUGIN_AFTER_BUILD FALSE)
    target_sources(TelecasterFACGCE PRIVATE Plugin.cpp GuitarEditor.h FretboardState.h FacetMpe.h)
    # Keep the existing standalone settings filename compatible with Windows.
    target_compile_definitions(TelecasterFACGCE_Standalone PRIVATE JUCE_STANDALONE_SETTINGS_NAME="SONFORM Telecaster FACGCE")
    target_compile_definitions(TelecasterFACGCE PRIVATE TELECASTER_FACGCE=1)
    target_compile_definitions(TelecasterFACGCE PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
    target_link_libraries(TelecasterFACGCE PRIVATE GuitarDSP juce::juce_audio_utils juce::juce_recommended_config_flags)

    juce_add_console_app(TelecasterEditorChecks PRODUCT_NAME "Telecaster Editor Checks")
    target_sources(TelecasterEditorChecks PRIVATE EditorChecks.cpp)
    target_link_libraries(TelecasterEditorChecks PRIVATE TelecasterFACGCE juce::juce_audio_utils)
    add_test(NAME telecaster_editor COMMAND TelecasterEditorChecks)
endif()
