cmake_minimum_required(VERSION 3.24)
project(district-zero-rain LANGUAGES C CXX)

set(engine_dir "${CMAKE_CURRENT_SOURCE_DIR}/External/TsukinoEngine")
if(WIN32)
    # The engine looks for this NuGet package when enabling its model importer.
    include(FetchContent)
    FetchContent_Declare(assimp_nuget
        URL https://api.nuget.org/v3-flatcontainer/assimpcpp/5.0.1.6/assimpcpp.5.0.1.6.nupkg
        URL_HASH SHA512=2fb62be010f41355237d4947b26ce28dafffe5d609c970948a7b080726338f2b5a6fec8d03ce31d3c1e8310aba7eee74fa33ba26f08807f0b5fc0af7223ac8e0
        DOWNLOAD_NAME AssimpCpp.zip
        SOURCE_DIR "${engine_dir}/.build/packages/AssimpCpp.5.0.1.6"
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    # The engine uses this path for both configurations. Avoid extracting over a
    # complete package while another configuration is compiling against it.
    file(MAKE_DIRECTORY "${engine_dir}/.build")
    file(LOCK "${engine_dir}/.build/assimp-restore.lock" TIMEOUT 120)
    set(assimp_native "${engine_dir}/.build/packages/AssimpCpp.5.0.1.6/build/native")
    if(NOT EXISTS "${assimp_native}/include/assimp/Importer.hpp" OR
       NOT EXISTS "${assimp_native}/bin/Release/assimp-vc142-mt.dll" OR
       NOT EXISTS "${assimp_native}/bin/Debug/assimp-vc142-mtd.dll")
        FetchContent_MakeAvailable(assimp_nuget)
    endif()
    file(LOCK "${engine_dir}/.build/assimp-restore.lock" RELEASE)
endif()

add_subdirectory(External/TsukinoEngine)
if(CMAKE_SYSTEM_NAME STREQUAL "Darwin")
    # The pinned AssetManager uses std::format without including its libc++ header.
    set_property(SOURCE "${engine_dir}/Tsukino.Engine/src/Asset/AssetManager.cpp"
        TARGET_DIRECTORY Tsukino.Engine APPEND PROPERTY COMPILE_OPTIONS -include format)
    # These two engine sources use FLT_MAX for their geometry bounds.
    set_property(SOURCE "${engine_dir}/Tsukino.EngineIntegration/src/ECS/System/HeightmapGenerationSystem.cpp"
        TARGET_DIRECTORY Tsukino.EngineIntegration APPEND PROPERTY COMPILE_OPTIONS -include cfloat)
endif()
include(cmake/AssetStreams.cmake)
include(cmake/OverlayDepth.cmake)
include(cmake/music-loop/MusicLoop.cmake)
set(game_assets "${CMAKE_CURRENT_SOURCE_DIR}/Assets")
if(WIN32 AND MSVC AND CMAKE_BUILD_TYPE STREQUAL "Release")
    set(game_assets "${CMAKE_CURRENT_SOURCE_DIR}/Assets/Audio")
elseif(CMAKE_SYSTEM_NAME STREQUAL "Darwin" AND CMAKE_BUILD_TYPE STREQUAL "Release")
    # MacBundle.cmake puts the runtime forms directly in Contents/Resources.
    set(game_assets "")
endif()
set(desktop_badge "${CMAKE_CURRENT_SOURCE_DIR}/branding/DistrictZeroRain")
tsukino_add_app(DistrictZeroRain
    ICON "${desktop_badge}.ico"
    SOURCES src/main.cpp src/Game.cpp src/Presentation.cpp src/Sound.cpp
    BUNDLE_ID "io.github.harukiexplorer.district-zero-rain"
    ASSET_DIRS ${game_assets}
)
if(WIN32)
    # Tsukino uses this resource for both the window and the executable.
    set_property(SOURCE "${CMAKE_CURRENT_BINARY_DIR}/DistrictZeroRain_icon.rc"
        APPEND PROPERTY OBJECT_DEPENDS "${desktop_badge}.ico")
elseif(CMAKE_SYSTEM_NAME STREQUAL "Darwin")
    target_sources(DistrictZeroRain PRIVATE "${desktop_badge}.icns")
    set_source_files_properties("${desktop_badge}.icns" PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
    set_target_properties(DistrictZeroRain PROPERTIES MACOSX_BUNDLE_ICON_FILE "DistrictZeroRain.icns")
endif()
tsukino_add_shaders(DistrictZeroRain "${CMAKE_CURRENT_SOURCE_DIR}/Assets/Shaders")
target_compile_definitions(DistrictZeroRain PRIVATE
    "$<$<CONFIG:Debug>:DISTRICT_ZERO_AUDIO_SOURCE_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}/Assets/Audio\">"
)
set_target_properties(DistrictZeroRain PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/bin/$<CONFIG>"
)
if(WIN32 OR CMAKE_SYSTEM_NAME STREQUAL "Darwin")
    set(DISTRICT_ZERO_PRIVATE_EFFECTS_DIR "" CACHE PATH "Directory of game-ready Audiostock edits")
    if(NOT DISTRICT_ZERO_PRIVATE_EFFECTS_DIR AND DEFINED ENV{DISTRICT_ZERO_PRIVATE_EFFECTS_DIR})
        set(DISTRICT_ZERO_PRIVATE_EFFECTS_DIR "$ENV{DISTRICT_ZERO_PRIVATE_EFFECTS_DIR}")
    elseif(WIN32 AND NOT DISTRICT_ZERO_PRIVATE_EFFECTS_DIR AND DEFINED ENV{LOCALAPPDATA})
        set(DISTRICT_ZERO_PRIVATE_EFFECTS_DIR "$ENV{LOCALAPPDATA}/district-zero-rain/licensed-cues")
    endif()
    file(TO_CMAKE_PATH "${DISTRICT_ZERO_PRIVATE_EFFECTS_DIR}" DISTRICT_ZERO_PRIVATE_EFFECTS_DIR)
    include(cmake/EmbeddedEffects.cmake)
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(GameTests tests/GameTests.cpp src/Game.cpp)
    target_compile_features(GameTests PRIVATE cxx_std_20)
    target_compile_options(GameTests PRIVATE "$<$<CXX_COMPILER_ID:MSVC>:/utf-8>")
    target_include_directories(GameTests PRIVATE src)
    add_test(NAME gameplay COMMAND GameTests)
    add_executable(AcousticsTests tests/AcousticsTests.cpp)
    target_compile_features(AcousticsTests PRIVATE cxx_std_20)
    target_include_directories(AcousticsTests PRIVATE tools)
    add_test(NAME acoustics COMMAND AcousticsTests)
    add_executable(MusicLoopTests tests/MusicLoopTests.cpp)
    target_compile_features(MusicLoopTests PRIVATE cxx_std_20)
    target_include_directories(MusicLoopTests PRIVATE cmake/music-loop)
    target_link_libraries(MusicLoopTests PRIVATE Tsukino.Audio miniaudio)
    add_test(NAME music_loop COMMAND MusicLoopTests "${CMAKE_CURRENT_SOURCE_DIR}/tests/loop-steps.flac")
    if(WIN32 AND CMAKE_BUILD_TYPE STREQUAL "Release")
        # Release resolves the engine root beside the executable, so the junction
        # fixture can run entirely in a temporary directory.
        add_executable(FontCacheTests tests/FontCacheTests.cpp)
        target_compile_features(FontCacheTests PRIVATE cxx_std_20)
        target_compile_options(FontCacheTests PRIVATE "$<$<CXX_COMPILER_ID:MSVC>:/utf-8>")
        target_link_libraries(FontCacheTests PRIVATE Tsukino.Engine)
        add_test(NAME font_cache COMMAND powershell -NoProfile -NonInteractive
            -ExecutionPolicy Bypass -File "${CMAKE_CURRENT_SOURCE_DIR}/tests/FontCacheTests.ps1"
            "$<TARGET_FILE:FontCacheTests>" "${TSUKINO_ASSIMP_RUNTIME_DLL}")
    endif()
endif()

if(WIN32 AND MSVC AND CMAKE_BUILD_TYPE STREQUAL "Release")
    include(cmake/Portable.cmake)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Darwin" AND CMAKE_BUILD_TYPE STREQUAL "Release")
    include(cmake/MacBundle.cmake)
endif()
