cmake_minimum_required(VERSION 3.22)
project(Surface VERSION 1.0.0 LANGUAGES C CXX)

include(CTest)
option(SURFACE_DSP_ONLY "Configure only the dependency-free DSP check" OFF)
if(BUILD_TESTING)
    add_executable(SurfaceDSPCheck Tests/AscentCheck.cpp)
    target_compile_features(SurfaceDSPCheck PRIVATE cxx_std_17)
    add_test(NAME SurfaceDSPCheck COMMAND SurfaceDSPCheck)
endif()
if(SURFACE_DSP_ONLY)
    return()
endif()

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.12
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

set(formats VST3)
if(APPLE)
    list(APPEND formats AU)
endif()
juce_add_plugin(Surface
    COMPANY_NAME "D.A PRODUCTION"
    BUNDLE_ID com.daproduction.surface
    PLUGIN_MANUFACTURER_CODE DaPr
    PLUGIN_CODE Surf
    PRODUCT_NAME "SURFACE"
    FORMATS ${formats}
    VST3_CATEGORIES Fx Filter
    AU_MAIN_TYPE kAudioUnitType_Effect
    COPY_PLUGIN_AFTER_BUILD FALSE)

juce_add_binary_data(IcebreakArt SOURCES
    Assets/panel.png Assets/knob.png Assets/socket.png
    Assets/track.png Assets/thumb.png Assets/button.png)
set_target_properties(IcebreakArt PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_sources(Surface PRIVATE Source/Surface.cpp)
target_compile_features(Surface PRIVATE cxx_std_17)
target_compile_definitions(Surface PRIVATE
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(Surface PRIVATE IcebreakArt juce::juce_audio_utils
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

