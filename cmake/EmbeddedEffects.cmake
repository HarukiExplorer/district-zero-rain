if(WIN32)
    enable_language(RC)
    set(effect_resources "#pragma code_page(65001)\n")
else()
    enable_language(ASM)
    set(effect_resources "")
endif()
set(effect_inputs)
set(effect_cues
    curtain-coils shatter overload power-coupler seeker-carrier
    seeker-focused enemy-needle enemy-fan enemy-ring
    boss-salvo raven-wingbanks boss-spiral curtain-release reverb-transmit tide-pressure
    bomb-rail bomb-fan-rack bomb-fan-center bomb-echo-query
    reactor-trip hull-rupture disengage
    wreck-rail-rupture wreck-rail-core wreck-wing-rupture wreck-wing-core
    wreck-relay-rupture wreck-relay-core wreck-sluice-rupture wreck-sluice-core
    wreck-crown-rupture wreck-crown-core
    armor-rivet armor-seam armor-plate armor-boss shield-deflect
    pulse pulse-focused fan-discharge fan-focused
    bomb-fan-wings bomb-echo-link-1 bomb-echo-link-2 bomb-echo-link-3
    signal redline transmission blackout hold resume gate-knocks carriage-receiver practice-lock
    flyby-draft canopy-wake slackline-snap carriage-contactor
    menu-step menu-confirm menu-back crossing-bell wire-tension relay-triplet valve-intake register-seal
    extra-focus extra-gear extra-ring-fall dawn-siren extend bomb-reload
    relay-cutoff phase-decoded carrier-beat return-scan spring-head vortex-intake rose-glass type-register
    valve-unlock valve-strike
    power-overflow near-miss slipstream-2 slipstream-3 slipstream-4
    canopy-strike pressure-reversal breach)
# Render the new cuts once with the project's SDL build, on both platforms.
# Original edits and generated WAVs stay out of the portable package.
add_executable(CookEffects tools/CookEffects.cpp)
target_compile_features(CookEffects PRIVATE cxx_std_20)
target_link_libraries(CookEffects PRIVATE SDL3::SDL3-static)
target_compile_options(CookEffects PRIVATE "$<$<CXX_COMPILER_ID:MSVC>:/utf-8>")
set(effect_edits
    pulse pulse-focused fan-discharge fan-focused seeker-carrier seeker-focused
    armor-rivet armor-seam armor-plate armor-boss shield-deflect shatter heavy-break drone-break
    enemy-needle enemy-fan enemy-ring boss-salvo raven-wingbanks reverb-transmit tide-pressure
    boss-spiral curtain-release pilot-rail pilot-rack pilot-center pilot-pair pilot-wings
    crossing-bell wire-tension relay-triplet valve-intake register-seal return-scan type-register extra-focus extra-gear
    bomb-fan-rack bomb-fan-wings bomb-echo-query bomb-echo-link-1 bomb-echo-link-2 bomb-echo-link-3
    pilot-echo pilot-link-1 pilot-link-2 pilot-link-3 near-miss canopy-strike breach
    curtain-coils redline reactor-trip wreck-rail-core wreck-wing-core wreck-relay-core
    wreck-sluice-core wreck-crown-core wreck-mirror-core
    menu-step menu-confirm menu-back signal bomb-reload power-coupler)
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
