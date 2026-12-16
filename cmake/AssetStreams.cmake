# Use the engine's cache implementation and font readers. Route file reads
# through the audio VFS's resource streams and keep the desktop debug root.
function(district_enable_asset_streams)
    set(original "${engine_dir}/Tsukino.Core/src/IO/FileSystem.cpp")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${original}")
    file(READ "${original}" source)
    # ec526ff keeps a reference into a temporary path iterator. MSVC stores
    # the component on the iterator itself. Copy it before the iterator dies
    # so a leading ".." is rejected even when the paths share a volume.
    string(REPLACE "const std::filesystem::path& first = *rel.begin();"
        "const std::filesystem::path first = *rel.begin();" source "${source}")
    set(header "#include <Tsukino/Core/IO/FileSystem.hpp>")
    set(whole "return SDL_LoadFile(path.string().c_str(), &size);")
    set(open "SDL_IOFromFile(path.string().c_str(), \"rb\")")
    set(root "FileSystem::GetAssetRootPath() {\n#if TSUKINO_ASSETS_FROM_SOURCE_TREE")
    foreach(anchor IN ITEMS header whole open root)
        string(FIND "${source}" "${${anchor}}" index)
        if(index EQUAL -1)
            message(FATAL_ERROR "Cannot locate the engine's asset read hook: ${anchor}")
        endif()
    endforeach()
    string(REPLACE "${header}" "${header}\n#include \"AssetStream.hpp\"" source "${source}")
    string(REPLACE "${whole}" "SDL_IOStream* stream = detail::OpenForRead(path);
            return stream ? SDL_LoadFile_IO(stream, &size, true) : nullptr;" source "${source}")
    string(REPLACE "${open}" "detail::OpenForRead(path)" source "${source}")
    string(REPLACE "${root}" "FileSystem::GetAssetRootPath() {
#if TSUKINO_ASSETS_FROM_SOURCE_TREE && defined(DISTRICT_ZERO_SOURCE_ROOT)
        return Tsukino::Core::Path(DISTRICT_ZERO_SOURCE_ROOT);
#elif TSUKINO_ASSETS_FROM_SOURCE_TREE" source "${source}")

    set(patched "${CMAKE_CURRENT_BINARY_DIR}/district-audio/FileSystem.cpp")
    set(streams "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/music-loop")
    file(CONFIGURE OUTPUT "${patched}" CONTENT "${source}" @ONLY)
    get_target_property(sources Tsukino.Core SOURCES)
    if(NOT original IN_LIST sources)
        message(FATAL_ERROR "Cannot locate FileSystem.cpp in Tsukino.Core")
    endif()
    list(REMOVE_ITEM sources "${original}")
    list(APPEND sources "${patched}" "${streams}/AssetStream.cpp")
    set_property(TARGET Tsukino.Core PROPERTY SOURCES "${sources}")
    set_source_files_properties("${patched}" TARGET_DIRECTORY Tsukino.Core PROPERTIES
        INCLUDE_DIRECTORIES "${streams}"
        COMPILE_DEFINITIONS "$<$<CONFIG:Debug>:DISTRICT_ZERO_SOURCE_ROOT=\"${CMAKE_CURRENT_SOURCE_DIR}\">")
endfunction()

district_enable_asset_streams()
