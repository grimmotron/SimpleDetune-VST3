cmake_minimum_required(VERSION 3.25.0)

# ---------------------------------------------------------------------------
# Path to the VST3 SDK (the folder that contains pluginterfaces, public.sdk,
# vstgui4 ...). Change it here or pass -Dvst3sdk_SOURCE_DIR=... to CMake.
# ---------------------------------------------------------------------------
set(vst3sdk_SOURCE_DIR "C:/SDKs/vst3sdk" CACHE PATH "Path to the VST3 SDK")

if(NOT EXISTS "${vst3sdk_SOURCE_DIR}/CMakeLists.txt")
    message(FATAL_ERROR "VST3 SDK not found in '${vst3sdk_SOURCE_DIR}'. "
                        "Set vst3sdk_SOURCE_DIR to the SDK folder.")
endif()

project(SimpleDetune
    VERSION 1.0.0.0
    DESCRIPTION "Simple Detune - semitone pitch shifter"
)

# We only need the SDK libraries, not its example plug-ins
set(SMTG_ENABLE_VST3_PLUGIN_EXAMPLES  OFF CACHE BOOL "" FORCE)
set(SMTG_ENABLE_VST3_HOSTING_EXAMPLES OFF CACHE BOOL "" FORCE)
# Don't try to create a symlink in the system VST3 folder (needs admin rights on Windows).
# Copy build/VST3/Release/SimpleDetune.vst3 to your VST3 folder yourself instead.
set(SMTG_CREATE_PLUGIN_LINK OFF CACHE BOOL "" FORCE)

add_subdirectory(${vst3sdk_SOURCE_DIR} ${PROJECT_BINARY_DIR}/vst3sdk)
smtg_enable_vst3_sdk()

smtg_add_vst3plugin(SimpleDetune
    source/version.h
    source/paramids.h
    source/cids.h
    source/processor.h
    source/processor.cpp
    source/controller.h
    source/controller.cpp
    source/entry.cpp
)

smtg_target_configure_version_file(SimpleDetune)

target_compile_features(SimpleDetune PUBLIC cxx_std_17)
target_link_libraries(SimpleDetune PRIVATE sdk vstgui_support)

# The GUI description and all graphics get packed into the plug-in
smtg_target_add_plugin_resources(SimpleDetune
    RESOURCES
        resource/detune.uidesc
        resource/background.png
        resource/background_2x.png
        resource/knob.png
        resource/knob_2x.png
        resource/value.png
        resource/value_2x.png
)
