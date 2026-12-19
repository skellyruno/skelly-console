cmake_minimum_required(VERSION 3.22)
project(SkellyConsole VERSION 1.7.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

# ---------------------------------------------------------------------------
# Optional Paths (override via -DJUCE_DIR=... and -DASIO_SDK_DIR=...)
# ---------------------------------------------------------------------------
set(JUCE_DIR "" CACHE PATH "Path to local JUCE checkout (if empty, FetchContent downloads JUCE 8.0.4)")
set(ASIO_SDK_DIR "" CACHE PATH "Path to Steinberg ASIO SDK root (contains common/asio.h & host/pc/asiolist.h)")
option(SKELLY_BUILD_VIRTUAL_ASIO "Build SkellyASIO64.dll virtual ASIO driver (Windows x64)" ON)

if(JUCE_DIR AND EXISTS "${JUCE_DIR}/CMakeLists.txt")
    add_subdirectory("${JUCE_DIR}" "${CMAKE_BINARY_DIR}/JUCE")
else()
    include(FetchContent)
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.4
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(JUCE)
endif()

# ---------------------------------------------------------------------------
# 1. Standalone Host Application: SkellyConsole.exe
# ---------------------------------------------------------------------------
juce_add_gui_app(SkellyConsole
    PRODUCT_NAME        "Skelly Console"
    COMPANY_NAME        "Skelly Audio"
    BUNDLE_ID           "uno.skellr.skellyconsole"
    VERSION             ${PROJECT_VERSION}
    ICON_BIG            "${CMAKE_CURRENT_SOURCE_DIR}/assets/icon/skelly_emblem.png"
)
juce_generate_juce_header(SkellyConsole)
juce_add_binary_data(SkellyBrand SOURCES assets/icon/skelly_emblem.png)

target_sources(SkellyConsole PRIVATE
    src/Main.cpp
    src/engine/AudioEngine.h
    src/engine/AudioEngine.cpp
    src/engine/ChannelStripEngine.h
    src/engine/ChannelStripEngine.cpp
    src/engine/AutoUpdater.h
    src/engine/AutoUpdater.cpp
    src/ui/SkellyLookAndFeel.h
    src/ui/SkellyLookAndFeel.cpp
    src/ui/LevelMeter.h
    src/ui/PluginSlotComponent.h
    src/ui/ChannelStripComponent.h
    src/ui/ChannelStripComponent.cpp
    src/ui/MasterSectionComponent.h
    src/ui/MasterSectionComponent.cpp
    src/ui/TopBarComponent.h
    src/ui/TopBarComponent.cpp
    src/ui/MainComponent.h
    src/ui/MainComponent.cpp
    shared/SkellyBridgeProtocol.h
    shared/SkellySharedMemory.h
)

target_include_directories(SkellyConsole PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${CMAKE_CURRENT_SOURCE_DIR}/shared"
)

# Enable hardware ASIO in JUCE when Steinberg ASIO SDK is provided
set(SKELLY_HAS_ASIO_SDK 0)
if(ASIO_SDK_DIR AND EXISTS "${ASIO_SDK_DIR}/common/asio.h")
    set(SKELLY_HAS_ASIO_SDK 1)
    target_include_directories(SkellyConsole PRIVATE
        "${ASIO_SDK_DIR}/common"
        "${ASIO_SDK_DIR}/host"
        "${ASIO_SDK_DIR}/host/pc"
    )
    message(STATUS "[SkellyConsole] Steinberg ASIO SDK found at: ${ASIO_SDK_DIR} (Hardware ASIO enabled)")
else()
    message(STATUS "[SkellyConsole] ASIO_SDK_DIR not set. Building with WASAPI + Simulated 8x8 Interface.")
    message(STATUS "                Pass -DASIO_SDK_DIR=C:/SDKs/asiosdk to enable hardware ASIO + SkellyASIO64.dll.")
endif()

target_compile_definitions(SkellyConsole PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_APPLICATION_NAME_STRING="$<TARGET_PROPERTY:SkellyConsole,JUCE_PRODUCT_NAME>"
    JUCE_APPLICATION_VERSION_STRING="$<TARGET_PROPERTY:SkellyConsole,JUCE_VERSION>"
    JUCE_PLUGINHOST_VST3=1
    JUCE_ASIO=${SKELLY_HAS_ASIO_SDK}
    JUCE_WASAPI=1
    JUCE_DIRECTSOUND=0
    JUCE_DIRECT2D=1
    SKELLY_VERSION_STRING="${PROJECT_VERSION}"
    _CRT_SECURE_NO_WARNINGS
 )
target_compile_options(SkellyConsole PRIVATE $<$<CXX_COMPILER_ID:MSVC>:/utf-8>)

target_link_libraries(SkellyConsole PRIVATE
    SkellyBrand
    juce::juce_audio_basics
    juce::juce_audio_devices
    juce::juce_audio_formats
    juce::juce_audio_processors
    juce::juce_audio_utils
    juce::juce_core
    juce::juce_data_structures
    juce::juce_events
    juce::juce_graphics
    juce::juce_gui_basics
    juce::juce_gui_extra
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)

# ---------------------------------------------------------------------------
# 2. 64-bit Virtual ASIO Driver DLL: SkellyASIO64.dll (Windows x64)
# ---------------------------------------------------------------------------
if(WIN32)
    target_link_libraries(SkellyConsole PRIVATE dwmapi)
endif()

if(WIN32 AND SKELLY_BUILD_VIRTUAL_ASIO)
    add_library(SkellyASIO64 SHARED
        driver/SkellyASIO64.h
        driver/SkellyASIO64.cpp
        driver/SkellyASIO64.def
        shared/SkellyBridgeProtocol.h
        shared/SkellySharedMemory.h
    )
    target_include_directories(SkellyASIO64 PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/driver"
        "${CMAKE_CURRENT_SOURCE_DIR}/shared"
    )
    if(SKELLY_HAS_ASIO_SDK)
        target_include_directories(SkellyASIO64 PRIVATE
            "${ASIO_SDK_DIR}/common"
            "${ASIO_SDK_DIR}/host/pc"
        )
        target_compile_definitions(SkellyASIO64 PRIVATE SKELLY_USE_OFFICIAL_ASIO_HEADERS=1)
    else()
        # Self-contained ABI-compatible IASIO definitions are included in SkellyASIO64.h
        target_compile_definitions(SkellyASIO64 PRIVATE SKELLY_USE_OFFICIAL_ASIO_HEADERS=0)
    endif()
    target_compile_definitions(SkellyASIO64 PRIVATE
        WIN32_LEAN_AND_MEAN
        NOMINMAX
        _CRT_SECURE_NO_WARNINGS
    )
    target_link_libraries(SkellyASIO64 PRIVATE
        ole32
        advapi32
        avrt
        winmm
    )
    set_target_properties(SkellyASIO64 PROPERTIES
        OUTPUT_NAME "SkellyASIO64"
        PREFIX ""
    )
endif()

# Copy Blender-rendered hardware assets only when the optional directory exists.
if(IS_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/assets/hardware")
add_custom_command(TARGET SkellyConsole POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:SkellyConsole>/assets/hardware"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/hardware"
        "$<TARGET_FILE_DIR:SkellyConsole>/assets/hardware"
    COMMENT "Copying Skelly Console hardware assets (if rendered)"
)
endif()
