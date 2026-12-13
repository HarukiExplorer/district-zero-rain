# Backport of the linked font-cache fix (tsukinokun/TsukinoEngine#2) for
# engine revision 070c393. Compile the three fixed sources in their original
# targets so fresh checkouts use the same fix without modifying the submodule.
function(district_replace_engine_source module relative_path)
    set(original "${engine_dir}/${module}/src/${relative_path}")
    get_target_property(sources "${module}" SOURCES)
    if(NOT original IN_LIST sources)
        message(FATAL_ERROR "Font-cache backport no longer matches engine source: ${original}")
    endif()
    get_filename_component(filename "${relative_path}" NAME)
    list(REMOVE_ITEM sources "${original}")
    list(APPEND sources "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/${filename}")
    set_property(TARGET "${module}" PROPERTY SOURCES "${sources}")
endfunction()

district_replace_engine_source(Tsukino.Core "IO/FileSystem.cpp")
# The desktop Debug build reads raw artwork and the shaders compiled in Assets/.
# Resolve these from the same tree even when launched directly from bin/Debug.
set_property(SOURCE "${CMAKE_CURRENT_LIST_DIR}/FileSystem.cpp"
    TARGET_DIRECTORY Tsukino.Core APPEND PROPERTY COMPILE_DEFINITIONS
    "$<$<CONFIG:Debug>:DISTRICT_ZERO_SOURCE_ROOT=\"${CMAKE_CURRENT_SOURCE_DIR}\">")
district_replace_engine_source(Tsukino.Engine "Asset/Font/DynamicFontImporter.cpp")
district_replace_engine_source(Tsukino.Engine "Asset/Font/DynamicFontLoader.cpp")
