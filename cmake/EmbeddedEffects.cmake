if(NOT WIN32)
    message(FATAL_ERROR "Embedded game effects require a Windows build")
endif()

enable_language(RC)
set(effect_resources "#pragma code_page(65001)\n")
set(effect_inputs)
set(effect_cues curtain-coils shatter overload power-coupler seeker-carrier)
# Existing five-cue sets can use the game's original attack audio. Watch for
# optional licensed mixes so that adding one also refreshes an existing build.
file(GLOB optional_effects CONFIGURE_DEPENDS
    "${DISTRICT_ZERO_PRIVATE_EFFECTS_DIR}/seeker-focused.wav"
    "${DISTRICT_ZERO_PRIVATE_EFFECTS_DIR}/boss-salvo.wav")
foreach(wave IN LISTS optional_effects)
    get_filename_component(cue "${wave}" NAME_WE)
    list(APPEND effect_cues "${cue}")
endforeach()
foreach(cue IN LISTS effect_cues)
    set(wave "${DISTRICT_ZERO_PRIVATE_EFFECTS_DIR}/${cue}.wav")
    if(NOT EXISTS "${wave}")
        message(FATAL_ERROR "Missing game effect mix: ${wave}")
    endif()
    string(TOUPPER "DZR_${cue}" resource_name)
    string(REPLACE "-" "_" resource_name "${resource_name}")
    string(APPEND effect_resources "${resource_name} RCDATA \"${wave}\"\n")
    list(APPEND effect_inputs "${wave}")
endforeach()

set(effect_resource_file "${CMAKE_CURRENT_BINARY_DIR}/embedded-effects.rc")
file(CONFIGURE OUTPUT "${effect_resource_file}" CONTENT "${effect_resources}" @ONLY)
set_source_files_properties("${effect_resource_file}" PROPERTIES OBJECT_DEPENDS "${effect_inputs}")
target_sources(DistrictZeroRain PRIVATE "${effect_resource_file}")
set_property(SOURCE "${CMAKE_CURRENT_LIST_DIR}/tsukino-font-cache/FileSystem.cpp"
    TARGET_DIRECTORY Tsukino.Core APPEND PROPERTY COMPILE_DEFINITIONS
    DISTRICT_ZERO_EMBEDDED_EFFECTS
    "$<$<CONFIG:Debug>:DISTRICT_ZERO_AUDIO_SOURCE_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}/Assets/Audio\">")
