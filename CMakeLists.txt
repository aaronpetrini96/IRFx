cmake_minimum_required(VERSION 3.22)

project(IRFx VERSION 1.0.7)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_subdirectory(JUCE)

# Auto-add: any .cpp/.h dropped under Source/ is picked up on the next configure.
file(GLOB_RECURSE IRFX_SOURCE_FILES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/*.h")
file(GLOB_RECURSE IRFX_RESOURCE_FILES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/Resources/*")
list(FILTER IRFX_RESOURCE_FILES EXCLUDE REGEX "/\\.DS_Store$")

source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}/Source"
    PREFIX "Source"
    FILES ${IRFX_SOURCE_FILES})

source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}/Resources"
    PREFIX "Resources"
    FILES ${IRFX_RESOURCE_FILES})

juce_add_binary_data(IRFxData SOURCES ${IRFX_RESOURCE_FILES})

juce_add_plugin(IRFx
    VERSION ${PROJECT_VERSION}
    COMPANY_NAME "Aaron Petrini"
    BUNDLE_ID com.AaronPetrini.IRFx
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD TRUE
    PLUGIN_MANUFACTURER_CODE Manu
    PLUGIN_CODE Irfx
    FORMATS AU VST3 Standalone
    PRODUCT_NAME "IRFx")

juce_generate_juce_header(IRFx)

target_sources(IRFx
    PRIVATE
        ${IRFX_SOURCE_FILES}
        ${IRFX_RESOURCE_FILES})

target_include_directories(IRFx
    PRIVATE
        Source)

target_compile_definitions(IRFx
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_STRICT_REFCOUNTEDPOINTER=1)

target_link_libraries(IRFx
    PRIVATE
        IRFxData
        juce::juce_dsp
        juce::juce_gui_extra
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
