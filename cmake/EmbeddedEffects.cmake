if(NOT WIN32)
    message(FATAL_ERROR "Embedded game effects require a Windows build")
endif()

enable_language(RC)
set(effect_resources "#pragma code_page(65001)\n")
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
set(effect_lookup "")
foreach(cue IN LISTS effect_cues)
    set(wave "${DISTRICT_ZERO_PRIVATE_EFFECTS_DIR}/${cue}.wav")
    string(TOUPPER "DZR_${cue}" resource_name)
    string(REPLACE "-" "_" resource_name "${resource_name}")
    if(NOT EXISTS "${wave}")
        message(FATAL_ERROR "Missing game effect mix: ${wave}")
    endif()
    string(APPEND effect_lookup "    {\"${cue}.wav\", \"${resource_name}\"},\n")
    string(APPEND effect_resources "${resource_name} RCDATA \"${wave}\"\n")
    list(APPEND effect_inputs "${wave}")
endforeach()

set(effect_resource_file "${CMAKE_CURRENT_BINARY_DIR}/embedded-effects.rc")
file(CONFIGURE OUTPUT "${effect_resource_file}" CONTENT "${effect_resources}" @ONLY)
file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/DistrictZeroRainEmbeddedEffects.inc" CONTENT "${effect_lookup}" @ONLY)
set_source_files_properties("${effect_resource_file}" PROPERTIES OBJECT_DEPENDS "${effect_inputs}")
target_sources(DistrictZeroRain PRIVATE "${effect_resource_file}")
set_property(SOURCE "${CMAKE_CURRENT_LIST_DIR}/tsukino-font-cache/FileSystem.cpp"
    TARGET_DIRECTORY Tsukino.Core APPEND PROPERTY INCLUDE_DIRECTORIES "${CMAKE_CURRENT_BINARY_DIR}")
set_property(SOURCE "${CMAKE_CURRENT_LIST_DIR}/tsukino-font-cache/FileSystem.cpp"
    TARGET_DIRECTORY Tsukino.Core APPEND PROPERTY COMPILE_DEFINITIONS
    DISTRICT_ZERO_EMBEDDED_EFFECTS
    "$<$<CONFIG:Debug>:DISTRICT_ZERO_AUDIO_SOURCE_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}/Assets/Audio\">")
