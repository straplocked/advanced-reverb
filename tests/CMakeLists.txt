# Headless unit tests. Links the plugin's shared-code static library so tests
# exercise exactly the code that ships in the plugin formats.
add_executable(AdvancedReverbTests
    TestMain.cpp
    EngineTests.cpp
    PresetSoundTests.cpp
    ProcessorTests.cpp
    ConformanceTests.cpp
)

# The shared-code library links JUCE modules privately; borrow its include
# paths and definitions instead of re-adding the module sources here.
target_include_directories(AdvancedReverbTests PRIVATE
    "${CMAKE_SOURCE_DIR}/source"
    $<TARGET_PROPERTY:AdvancedReverb,INCLUDE_DIRECTORIES>)
target_compile_definitions(AdvancedReverbTests PRIVATE
    $<TARGET_PROPERTY:AdvancedReverb,COMPILE_DEFINITIONS>)

target_link_libraries(AdvancedReverbTests
    PRIVATE
        AdvancedReverb
        pfs_test
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)

target_compile_definitions(AdvancedReverbTests PRIVATE JUCE_UNIT_TESTS=1)

add_test(NAME AdvancedReverbTests COMMAND AdvancedReverbTests)

# Documentation screenshot host: opens the real editor in a window and runs the
# processor on a synthetic loop. Not a test; used by tools/capture_screenshots.sh.
add_executable(AdvancedReverbDocShotHost DocShotHost.cpp)
target_include_directories(AdvancedReverbDocShotHost PRIVATE
    $<TARGET_PROPERTY:AdvancedReverb,INCLUDE_DIRECTORIES>)
target_compile_definitions(AdvancedReverbDocShotHost PRIVATE
    $<TARGET_PROPERTY:AdvancedReverb,COMPILE_DEFINITIONS>)
target_link_libraries(AdvancedReverbDocShotHost PRIVATE AdvancedReverb)
