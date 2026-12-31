cmake_minimum_required(VERSION 3.22)
project(DreamDubChordsStation VERSION 2.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/JUCE" "${CMAKE_BINARY_DIR}/JUCE")
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/clap-juce-extensions" "${CMAKE_BINARY_DIR}/clap-juce-extensions")

juce_add_plugin(DreamDubChordsStation
    COMPANY_NAME "sCRAM pROJECT"
    BUNDLE_ID "com.scramproject.dreamdubchordsstation"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE Scrm
    PLUGIN_CODE Ddcs
    VST3_AUTO_MANIFEST FALSE
    FORMATS VST3 Standalone
    PRODUCT_NAME "Dream Dub Chords Station"
)

clap_juce_extensions_plugin(TARGET DreamDubChordsStation
    CLAP_ID "com.scramproject.dreamdubchordsstation"
    CLAP_FEATURES instrument synthesizer note-generator
)

target_sources(DreamDubChordsStation PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
)

target_compile_definitions(DreamDubChordsStation PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_USE_XSHM=0
    JUCE_USE_XRENDER=0
)

target_link_libraries(DreamDubChordsStation PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_recommended_config_flags
)

if(MINGW)
    target_link_libraries(DreamDubChordsStation PUBLIC wininet winmm ws2_32 ole32 oleaut32 uuid comdlg32 comctl32 shlwapi version imm32 rpcrt4 dbghelp setupapi dxgi d3d11 d2d1 dwmapi dcomp sapi ksuser gdi32 user32 shell32 advapi32)
    add_compile_definitions(JUCE_WIN32_PER_MONITOR_DPI_AWARE=1 JUCE_USE_WINDOWS_MEDIA_FORMAT=0 JUCE_ENABLE_ACCESSIBILITY=0)
    set_target_properties(DreamDubChordsStation PROPERTIES JUCE_VST3_AUTO_MANIFEST FALSE)
endif()

if(MINGW)
    foreach(tgt DreamDubChordsStation DreamDubChordsStation_VST3 DreamDubChordsStation_CLAP DreamDubChordsStation_Standalone)
        if(TARGET ${tgt})
            target_link_options(${tgt} PRIVATE -static -static-libgcc -static-libstdc++ -Wl,-Bstatic,--whole-archive -lwinpthread -Wl,--no-whole-archive)
        endif()
    endforeach()
endif()

if(UNIX AND NOT APPLE)
    target_link_options(DreamDubChordsStation_CLAP PRIVATE "-Wl,-z,nodelete")
    target_link_options(DreamDubChordsStation_VST3 PRIVATE "-Wl,-z,nodelete")
endif()
