# Assimp is a host tool dependency. The game opens the three Tsukino models as
# cooked TSM and has no dependency on a player's Homebrew installation.
find_package(assimp CONFIG REQUIRED)
set(cook_dir "${CMAKE_CURRENT_BINARY_DIR}/mac-asset-cook")
set(cooked_dir "${CMAKE_CURRENT_BINARY_DIR}/mac-game-resources")
add_executable(CookMacAsset tools/CookMacAsset.cpp)
set(model_importer "${engine_dir}/Tsukino.Engine/src/Asset/Model/ModelImporter.cpp")
set_property(SOURCE "${model_importer}" TARGET_DIRECTORY CookMacAsset Tsukino.Engine
    APPEND PROPERTY COMPILE_OPTIONS -include cfloat)
if(NOT TARGET tsukino_assimp)
    target_sources(CookMacAsset PRIVATE "${model_importer}")
endif()
target_link_libraries(CookMacAsset PRIVATE Tsukino.Engine assimp::assimp)
set_target_properties(CookMacAsset PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${cook_dir}")
file(MAKE_DIRECTORY "${cook_dir}")

function(district_bundle_file input folder)
    set_source_files_properties("${input}" PROPERTIES MACOSX_PACKAGE_LOCATION "Resources/${folder}")
    target_sources(DistrictZeroRain PRIVATE "${input}")
endfunction()

function(district_cook_mac_asset root relative extension cache)
    get_filename_component(folder "${relative}" DIRECTORY)
    get_filename_component(stem "${relative}" NAME_WE)
    set(output "${cooked_dir}/${cache}${folder}/${stem}.${extension}")
    add_custom_command(OUTPUT "${output}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${cook_dir}/${folder}"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${root}/${relative}" "${cook_dir}/${relative}"
        COMMAND CookMacAsset "${relative}" "${cooked_dir}/${cache}"
        WORKING_DIRECTORY "${cook_dir}"
        DEPENDS CookMacAsset "${root}/${relative}" ${ARGN}
        VERBATIM)
    district_bundle_file("${output}" "${cache}${folder}")
endfunction()

file(GLOB artwork CONFIGURE_DEPENDS RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}" "Assets/Art/*.png")
foreach(input IN LISTS artwork)
    district_cook_mac_asset("${CMAKE_CURRENT_SOURCE_DIR}" "${input}" ktx "")
endforeach()

set(builtin "Tsukino.BuiltIn/Assets")
set(font "${builtin}/Fonts/NotoSansCJKjp-Regular.otf")
add_custom_command(OUTPUT "${cook_dir}/${font}"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${cook_dir}/${builtin}/Fonts"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${engine_dir}/${font}" "${cook_dir}/${font}"
    DEPENDS "${engine_dir}/${font}" VERBATIM)
district_cook_mac_asset("${engine_dir}" "${builtin}/Fonts/Default.dfont" dfont "Cache/" "${cook_dir}/${font}")
foreach(model Cube Plane Sphere)
    district_cook_mac_asset("${engine_dir}" "${builtin}/Models/${model}.obj" tsm "Cache/")
endforeach()

file(GLOB tracks CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/Assets/Audio/*.flac")
foreach(track IN LISTS tracks)
    district_bundle_file("${track}" "Assets/Audio")
endforeach()

# A shader-only edit does not relink the game. Declare Metal binaries as real
# bundle resources so Ninja also refreshes an already-built .app.
foreach(folder "Assets/Shaders" "${builtin}/Shaders/bgfx" "${builtin}/Shaders/bgfx/Effekseer")
    if(folder STREQUAL "Assets/Shaders")
        set(root "${CMAKE_CURRENT_SOURCE_DIR}")
    else()
        set(root "${engine_dir}")
    endif()
    file(GLOB shaders CONFIGURE_DEPENDS RELATIVE "${root}/${folder}" "${root}/${folder}/*.ps.sc" "${root}/${folder}/*.vs.sc")
    foreach(shader IN LISTS shaders)
        set(binary "${root}/${folder}/metal/${shader}.bin")
        set_source_files_properties("${binary}" PROPERTIES GENERATED TRUE)
        district_bundle_file("${binary}" "${folder}/metal")
    endforeach()
endforeach()
district_bundle_file("${engine_dir}/LICENSE" "Licenses")
district_bundle_file("${engine_dir}/THIRD_PARTY_NOTICES.md" "Licenses")

# The engine's default post-build copy includes the editable font descriptor.
# Shipping only its ready-to-read cache avoids timestamp-driven reimports into
# a signed, read-only .app. Retain the bundled typeface's license alongside it.
add_custom_command(TARGET DistrictZeroRain POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E rm -f
        "$<TARGET_BUNDLE_CONTENT_DIR:DistrictZeroRain>/Resources/${builtin}/Fonts/Default.dfont"
        "$<TARGET_BUNDLE_CONTENT_DIR:DistrictZeroRain>/Resources/${font}"
    VERBATIM)
