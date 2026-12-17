if(WIN32)
    enable_language(RC)
    set(effect_resources "#pragma code_page(65001)\n")
else()
    enable_language(ASM)
    set(effect_resources "")
endif()
set(effect_inputs)
# One registry for the runtime clip order, the cooker's output set and the
# two native resource tables. A new alternate cannot silently miss a target.
set(effect_registry "${CMAKE_CURRENT_SOURCE_DIR}/src/EffectBank.inc")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${effect_registry}")
file(STRINGS "${effect_registry}" effect_list REGEX "^DZR_EFFECT")
set(effect_cues)
set(effect_edits)
foreach(row IN LISTS effect_list)
    if(NOT row MATCHES "^DZR_EFFECT[(][A-Za-z0-9_]+, \"([a-z0-9-]+)\", (source|edit|derived)[)]$")
        message(FATAL_ERROR "Invalid effect entry: ${row}")
    endif()
    if(NOT CMAKE_MATCH_2 STREQUAL "derived")
        list(APPEND effect_cues "${CMAKE_MATCH_1}")
    endif()
    if(NOT CMAKE_MATCH_2 STREQUAL "source")
        list(APPEND effect_edits "${CMAKE_MATCH_1}")
    endif()
endforeach()
# Render the new cuts once with the project's SDL build, on both platforms.
# Original edits and generated WAVs stay out of the portable package.
add_executable(CookEffects tools/CookEffects.cpp)
target_compile_features(CookEffects PRIVATE cxx_std_20)
target_link_libraries(CookEffects PRIVATE SDL3::SDL3-static)
target_compile_options(CookEffects PRIVATE "$<$<CXX_COMPILER_ID:MSVC>:/utf-8>")
set(mix_dir "${CMAKE_CURRENT_BINARY_DIR}/district-effects")
set(mix_inputs)
foreach(cue IN LISTS effect_cues)
    set(wave "${DISTRICT_ZERO_PRIVATE_EFFECTS_DIR}/${cue}.wav")
    if(NOT EXISTS "${wave}")
        message(FATAL_ERROR "Missing game effect mix: ${wave}")
    endif()
    list(APPEND mix_inputs "${wave}")
endforeach()
set(mix_outputs)
foreach(cue IN LISTS effect_edits)
    list(APPEND mix_outputs "${mix_dir}/${cue}.wav")
endforeach()
add_custom_command(OUTPUT ${mix_outputs}
    COMMAND CookEffects "${DISTRICT_ZERO_PRIVATE_EFFECTS_DIR}" "${mix_dir}" ${effect_edits}
    DEPENDS CookEffects ${mix_inputs}
    COMMENT "Mastering flight, combat and control sounds"
    VERBATIM)
add_custom_target(game-effects DEPENDS ${mix_outputs})
add_dependencies(DistrictZeroRain game-effects)

list(APPEND effect_cues ${effect_edits})
list(REMOVE_DUPLICATES effect_cues)
set(effect_lookup "")
set(effect_index "")
foreach(cue IN LISTS effect_cues)
    if(cue IN_LIST effect_edits)
        set(wave "${mix_dir}/${cue}.wav")
        set(origin "master")
    else()
        set(wave "${DISTRICT_ZERO_PRIVATE_EFFECTS_DIR}/${cue}.wav")
        set(origin "source")
    endif()
    if(WIN32)
        string(TOUPPER "DZR_${cue}" resource_name)
        string(REPLACE "-" "_" resource_name "${resource_name}")
        string(APPEND effect_resources "${resource_name} RCDATA \"${wave}\"\n")
    else()
        # Mach-O section names are limited to 16 bytes. Keep the lookup and
        # assembly in the same order so long cue names remain unambiguous.
        list(LENGTH effect_inputs index)
        set(resource_name "__dzr_s${index}")
        string(REPLACE "\\" "\\\\" asm_wave "${wave}")
        string(REPLACE "\"" "\\\"" asm_wave "${asm_wave}")
        string(APPEND effect_resources
            ".section __TEXT,${resource_name},regular,no_dead_strip\n.incbin \"${asm_wave}\"\n")
    endif()
    string(APPEND effect_lookup "    {\"${cue}.wav\", \"${resource_name}\"},\n")
    string(APPEND effect_index "${resource_name}\t${cue}.wav\t${origin}\n")
    list(APPEND effect_inputs "${wave}")
endforeach()
# Keep the verification index outside the app. A stale edit in the build
# tree must never take precedence over the file actually chosen above.
file(CONFIGURE OUTPUT "${mix_dir}/index.tsv" CONTENT "${effect_index}" @ONLY)

if(WIN32)
    set(effect_resource_file "${CMAKE_CURRENT_BINARY_DIR}/embedded-effects.rc")
    file(CONFIGURE OUTPUT "${effect_resource_file}" CONTENT "${effect_resources}" @ONLY)
    set_source_files_properties("${effect_resource_file}" PROPERTIES OBJECT_DEPENDS "${effect_inputs}")
else()
    set(effect_resource_file "${CMAKE_CURRENT_BINARY_DIR}/embedded-effects.s")
    file(CONFIGURE OUTPUT "${effect_resource_file}.in" CONTENT "${effect_resources}" @ONLY)
    # Reassemble when the audio changes, including with the Xcode generator.
    add_custom_command(OUTPUT "${effect_resource_file}"
        COMMAND "${CMAKE_COMMAND}" -E copy "${effect_resource_file}.in" "${effect_resource_file}"
        DEPENDS "${effect_resource_file}.in" ${effect_inputs}
        VERBATIM)
endif()
file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/DistrictZeroRainEmbeddedEffects.inc" CONTENT "${effect_lookup}" @ONLY)
target_sources(DistrictZeroRain PRIVATE "${effect_resource_file}")
set_property(SOURCE "${CMAKE_CURRENT_LIST_DIR}/music-loop/AssetStream.cpp"
    TARGET_DIRECTORY Tsukino.Core APPEND PROPERTY INCLUDE_DIRECTORIES "${CMAKE_CURRENT_BINARY_DIR}")
set_property(SOURCE "${CMAKE_CURRENT_LIST_DIR}/music-loop/AssetStream.cpp"
    TARGET_DIRECTORY Tsukino.Core APPEND PROPERTY COMPILE_DEFINITIONS DISTRICT_ZERO_EMBEDDED_EFFECTS)
