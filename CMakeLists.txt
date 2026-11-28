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
    FetchContent_MakeAvailable(assimp_nuget)
endif()

add_subdirectory(External/TsukinoEngine)
tsukino_add_app(DistrictZeroRain SOURCES src/main.cpp)
set_target_properties(DistrictZeroRain PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/bin/$<CONFIG>"
)
