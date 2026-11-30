cmake_minimum_required(VERSION 3.22)

project(PlaceboWizard VERSION 1.0.0 LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Force static runtime on Windows so the VST3 has no external MSVC runtime DLL dependencies
if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

include(FetchContent)

option(PLACEBO_WIZARD_BUILD_TESTS "Build audio pass-through and state verification tests" ON)

if(DEFINED JUCE_DIR AND EXISTS "${JUCE_DIR}/CMakeLists.txt")
    add_subdirectory("${JUCE_DIR}" "${CMAKE_BINARY_DIR}/JUCE")
else()
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.6
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(JUCE)
endif()

set(PLACEBO_PROCESSOR_SOURCES
    Source/PluginProcessor.h
    Source/PluginProcessor.cpp
    Source/ParameterIds.h
    Source/MeterBallistics.h
)

set(PLACEBO_EDITOR_SOURCES
    Source/PluginEditor.h
    Source/PluginEditor.cpp
    Source/WizardCharacter.h
    Source/WizardCharacter.cpp
    Source/MagicalParticleSystem.h
    Source/MagicalParticleSystem.cpp
    Source/PlaceboLookAndFeel.h
    Source/PlaceboLookAndFeel.cpp
    Source/LevelMeterComponent.h
    Source/LevelMeterComponent.cpp
)

juce_add_plugin(PlaceboWizard
    COMPANY_NAME "CRAY LDR"
    COMPANY_WEBSITE "https://github.com/elcrayldr/PLACEBO-WIZARD"
    PLUGIN_MANUFACTURER_CODE CrLd
    PLUGIN_CODE PlWz
    FORMATS VST3 Standalone
    PRODUCT_NAME "CRAY LDR - PLACEBO WIZARD"
    DESCRIPTION "The Ultimate Client Satisfaction Processor"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES "Fx|Tools"
)

target_sources(PlaceboWizard
    PRIVATE
        ${PLACEBO_PROCESSOR_SOURCES}
        ${PLACEBO_EDITOR_SOURCES}
)

target_include_directories(PlaceboWizard
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/Source"
)

target_compile_definitions(PlaceboWizard
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
        JUCE_STRICT_REFCOUNTEDPOINTER=1
)

target_link_libraries(PlaceboWizard
    PRIVATE
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

if(PLACEBO_WIZARD_BUILD_TESTS)
    enable_testing()

    juce_add_console_app(PlaceboWizardTests
        PRODUCT_NAME "PlaceboWizardTests"
    )

    target_sources(PlaceboWizardTests
        PRIVATE
            ${PLACEBO_PROCESSOR_SOURCES}
            Tests/PassThroughTests.cpp
    )

    target_include_directories(PlaceboWizardTests
        PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/Source"
    )

    target_compile_definitions(PlaceboWizardTests
        PRIVATE
            PLACEBO_WIZARD_HEADLESS_TESTS=1
            JUCE_WEB_BROWSER=0
            JUCE_USE_CURL=0
            JUCE_DISPLAY_SPLASH_SCREEN=0
            JUCE_STRICT_REFCOUNTEDPOINTER=1
    )

    target_link_libraries(PlaceboWizardTests
        PRIVATE
            juce::juce_audio_processors
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags
    )

    add_test(NAME PlaceboWizardPassThroughTests COMMAND PlaceboWizardTests)
endif()
