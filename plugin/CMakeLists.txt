cmake_minimum_required(VERSION 3.22)
project(SeekerGP5 VERSION 0.1.0 LANGUAGES C CXX OBJC OBJCXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET 12.0 CACHE STRING "")

include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE GIT_TAG 9.0.7 GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(SeekerGP5
    PRODUCT_NAME "Seeker GP5"
    COMPANY_NAME "InRed"
    BUNDLE_ID com.inred-music.seeker-gp5
    PLUGIN_MANUFACTURER_CODE InRd
    PLUGIN_CODE SkG5
    FORMATS AU
    AU_MAIN_TYPE kAudioUnitType_Effect)

# le son vient du dossier de la pédale : un seul code pour les deux
set(ROOT ${CMAKE_CURRENT_SOURCE_DIR}/..)
add_library(engine STATIC src/engine.c)
target_include_directories(engine PUBLIC src ${ROOT}/firmwares/seeker ${ROOT}/firmwares/seeker/dsp ${ROOT}/platform/dsp)
target_compile_definitions(engine PUBLIC GP5_HAS_PARAMS)
target_compile_options(engine PRIVATE -O2 -fno-builtin -fvisibility=hidden)

juce_add_binary_data(assets SOURCES ${ROOT}/docs/seeker/potentiometre.svg)
target_sources(SeekerGP5 PRIVATE src/processor.cpp)
target_compile_definitions(SeekerGP5 PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
target_link_libraries(SeekerGP5 PUBLIC engine assets juce::juce_audio_utils
    PRIVATE juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)

# vérifie le plugin contre run_effect.py et dessine sa fenêtre (test.sh)
juce_add_console_app(plugin_check)
target_sources(plugin_check PRIVATE test/check.cpp)
target_include_directories(plugin_check PRIVATE src)
target_link_libraries(plugin_check PRIVATE SeekerGP5 juce::juce_audio_utils)
