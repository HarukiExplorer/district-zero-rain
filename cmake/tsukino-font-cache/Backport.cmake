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
district_replace_engine_source(Tsukino.Engine "Asset/Font/DynamicFontImporter.cpp")
district_replace_engine_source(Tsukino.Engine "Asset/Font/DynamicFontLoader.cpp")
