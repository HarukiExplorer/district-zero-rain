# TextureImporter resolves its relative input from the host executable's folder.
# Each build rule stages one editable PNG there and produces one runtime KTX.
set(cook_dir "${CMAKE_CURRENT_BINARY_DIR}/texture-cook")
set(runtime_dir "${CMAKE_CURRENT_SOURCE_DIR}/bin/Release")
add_executable(CookTexture tools/CookTexture.cpp)
target_link_libraries(CookTexture PRIVATE Tsukino.Engine)
set_target_properties(CookTexture PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${cook_dir}")
file(GLOB source_art CONFIGURE_DEPENDS RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}" "Assets/Art/*.png")
set(cooked_art "")
foreach(input IN LISTS source_art)
    string(REGEX REPLACE "\\.png$" ".ktx" output "${input}")
    add_custom_command(
        OUTPUT "${runtime_dir}/${output}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${cook_dir}/Assets/Art" "${runtime_dir}/Assets/Art"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${CMAKE_CURRENT_SOURCE_DIR}/${input}" "${cook_dir}/${input}"
        COMMAND CookTexture "${input}" "${runtime_dir}"
        COMMAND "${CMAKE_COMMAND}" -E rm -f "${runtime_dir}/${input}"
        DEPENDS CookTexture "${CMAKE_CURRENT_SOURCE_DIR}/${input}"
        COMMENT "Cooking ${input}"
        VERBATIM)
    list(APPEND cooked_art "${runtime_dir}/${output}")
endforeach()
add_custom_target(game-textures DEPENDS ${cooked_art})
add_dependencies(DistrictZeroRain game-textures)

# Shader-only edits do not relink the game. Stage each compiled binary beside
# the executable as soon as Tsukino's shader compiler updates it.
set(shader_dir "${CMAKE_CURRENT_SOURCE_DIR}/Assets/Shaders")
file(GLOB shader_sources CONFIGURE_DEPENDS RELATIVE "${shader_dir}" "${shader_dir}/*.vs.sc" "${shader_dir}/*.ps.sc")
set(runtime_shaders "")
foreach(profile IN LISTS TSUKINO_SHADER_PROFILES)
    tsukino_shader_profile_info("${profile}" platform format)
    foreach(shader IN LISTS shader_sources)
        set(compiled "${shader_dir}/${format}/${shader}.bin")
        set(output_dir "${runtime_dir}/Assets/Shaders/${format}")
        set(output "${output_dir}/${shader}.bin")
        add_custom_command(OUTPUT "${output}"
            COMMAND "${CMAKE_COMMAND}" -E make_directory "${output_dir}"
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${compiled}" "${output}"
            DEPENDS "${compiled}" VERBATIM)
        list(APPEND runtime_shaders "${output}")
    endforeach()
endforeach()
add_custom_target(game-runtime-shaders DEPENDS ${runtime_shaders})
add_dependencies(DistrictZeroRain game-runtime-shaders)

# Install only the runtime component into a clean CPack staging directory.
set(runtime_component DistrictZeroRainRuntime)
install(TARGETS DistrictZeroRain RUNTIME DESTINATION . COMPONENT ${runtime_component})
install(FILES "${TSUKINO_ASSIMP_RUNTIME_DLL}" DESTINATION . COMPONENT ${runtime_component})
install(FILES ${cooked_art} DESTINATION Assets/Art COMPONENT ${runtime_component})
install(DIRECTORY Assets/Audio DESTINATION Assets COMPONENT ${runtime_component} FILES_MATCHING PATTERN "*.flac")
install(DIRECTORY Assets/Shaders DESTINATION Assets COMPONENT ${runtime_component} FILES_MATCHING PATTERN "*.bin")
install(DIRECTORY "${engine_dir}/Tsukino.BuiltIn/Assets/" DESTINATION Tsukino.BuiltIn/Assets
    COMPONENT ${runtime_component} FILES_MATCHING
    PATTERN "*.bin" PATTERN "*.dfont" PATTERN "*.otf" PATTERN "*.obj" PATTERN "*.txt")
install(FILES "${engine_dir}/LICENSE" DESTINATION Licenses COMPONENT ${runtime_component}
    RENAME TsukinoEngine-LICENSE.txt)
install(FILES "${engine_dir}/THIRD_PARTY_NOTICES.md" DESTINATION Licenses COMPONENT ${runtime_component})
install(FILES "${assimp_native}/LICENSE.txt" DESTINATION Licenses COMPONENT ${runtime_component}
    RENAME Assimp-LICENSE.txt)
install(FILES README.md README.en.md GUIDE.md GUIDE.en.md DESTINATION . COMPONENT ${runtime_component})
install(FILES media/DistrictZeroRain-Ultimate-60s.mp4 media/DistrictZeroRain-PV.jpg
    media/Study-Cue.jpg media/Study-Cue.en.jpg media/Study-Salvo.jpg media/Study-Salvo.en.jpg
    media/DistrictZeroRain-Title.en.jpg media/Viaduct.jpg media/Viaduct.en.jpg media/SignalTower.jpg media/SignalTower.en.jpg
    media/OldQuarter-Midboss.jpg media/OldQuarter-Flyby.jpg media/PilotSelect.png media/Gameplay.jpg media/Sentinel.jpg media/Tideworks-Valve.jpg
    media/OldQuarter-Midboss.en.jpg media/OldQuarter-Flyby.en.jpg media/PilotSelect.en.png media/Gameplay.en.jpg media/Sentinel.en.jpg media/Tideworks-Valve.en.jpg
    DESTINATION media COMPONENT ${runtime_component})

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
