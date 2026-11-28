# Install only the runtime component into a clean CPack staging directory.
set(runtime_component DistrictZeroRainRuntime)
install(TARGETS DistrictZeroRain RUNTIME DESTINATION . COMPONENT ${runtime_component})
install(FILES "${TSUKINO_ASSIMP_RUNTIME_DLL}" DESTINATION . COMPONENT ${runtime_component})
install(DIRECTORY Assets/ DESTINATION Assets COMPONENT ${runtime_component}
    FILES_MATCHING PATTERN "*.png" PATTERN "*.flac" PATTERN "*.wav" PATTERN "*.bin")
install(DIRECTORY "${engine_dir}/Tsukino.BuiltIn/Assets/" DESTINATION Tsukino.BuiltIn/Assets
    COMPONENT ${runtime_component} FILES_MATCHING
    PATTERN "*.bin" PATTERN "*.dfont" PATTERN "*.otf" PATTERN "*.obj" PATTERN "*.txt")
install(FILES "${engine_dir}/LICENSE" DESTINATION Licenses COMPONENT ${runtime_component}
    RENAME TsukinoEngine-LICENSE.txt)
install(FILES "${engine_dir}/THIRD_PARTY_NOTICES.md" DESTINATION Licenses COMPONENT ${runtime_component})
install(FILES "${assimp_native}/LICENSE.txt" DESTINATION Licenses COMPONENT ${runtime_component}
    RENAME Assimp-LICENSE.txt)
install(FILES README.md DESTINATION . COMPONENT ${runtime_component})

set(CMAKE_INSTALL_SYSTEM_RUNTIME_LIBS_SKIP TRUE)
include(InstallRequiredSystemLibraries)
if(NOT CMAKE_INSTALL_SYSTEM_RUNTIME_LIBS)
    message(FATAL_ERROR "MSVC redistributable libraries were not found.")
endif()
install(PROGRAMS ${CMAKE_INSTALL_SYSTEM_RUNTIME_LIBS} DESTINATION . COMPONENT ${runtime_component})

set(CPACK_GENERATOR ZIP)
set(CPACK_PACKAGE_FILE_NAME "DistrictZeroRain-Windows-x64")
set(CPACK_INCLUDE_TOPLEVEL_DIRECTORY OFF)
set(CPACK_PACKAGE_DIRECTORY "${CMAKE_BINARY_DIR}/packages")
set(CPACK_INSTALL_CMAKE_PROJECTS "${CMAKE_BINARY_DIR};${PROJECT_NAME};${runtime_component};/")
set(portable_archive "${CPACK_PACKAGE_DIRECTORY}/${CPACK_PACKAGE_FILE_NAME}.zip")
include(CPack)

add_custom_target(portable-zip
    COMMAND "${CMAKE_CPACK_COMMAND}" --config "${CMAKE_BINARY_DIR}/CPackConfig.cmake" -C Release
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_SOURCE_DIR}/dist"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            "${portable_archive}" "${CMAKE_SOURCE_DIR}/dist/"
    DEPENDS DistrictZeroRain
    VERBATIM)
