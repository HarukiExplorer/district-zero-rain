# Overlay draws go to the window backbuffer. The pinned engine replaces bgfx's
# initial swap chain with one that only specifies color, including on resize.
# Supply its depth attachment so the architecture prepass survives both paths.
function(district_enable_overlay_depth)
    set(original "${engine_dir}/Tsukino.Renderer/src/Bgfx/GraphicsContext.cpp")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${original}")
    file(READ "${original}" source)
    if(source MATCHES "swapChain\\.formatDepthStencil[ \t]*=")
        return()
    endif()
    set(anchor "swapChain.formatColor  = bgfx::TextureFormat::RGBA8;")
    string(FIND "${source}" "${anchor}" position)
    if(position EQUAL -1)
        message(FATAL_ERROR "Could not locate the engine's window swap-chain setup")
    endif()
    # Reverse Z retains precision on distant rail joints with floating depth.
    # The D3D11 overlay does not use stencil; D32F fits in the same four bytes.
    set(window_depth D24S8)
    if(WIN32)
        set(window_depth D32F)
    endif()
    set(window_color RGBA8)
    if(CMAKE_SYSTEM_NAME STREQUAL "Darwin")
        # CAMetalLayer exposes BGRA8 drawables. bgfx negotiates a fallback at
        # initialization but requires a supported explicit format on resize.
        set(window_color BGRA8)
    endif()
    string(REPLACE "${anchor}"
        "swapChain.formatDepthStencil = bgfx::TextureFormat::${window_depth};\n            swapChain.formatColor  = bgfx::TextureFormat::${window_color};" source "${source}")
    set(patched "${CMAKE_CURRENT_BINARY_DIR}/district-renderer/GraphicsContext.cpp")
    file(CONFIGURE OUTPUT "${patched}" CONTENT "${source}" @ONLY)
    get_target_property(sources Tsukino.Renderer SOURCES)
    if(NOT original IN_LIST sources)
        message(FATAL_ERROR "Could not replace GraphicsContext.cpp in Tsukino.Renderer")
    endif()
    list(REMOVE_ITEM sources "${original}")
    list(APPEND sources "${patched}")
    set_property(TARGET Tsukino.Renderer PROPERTY SOURCES "${sources}")
endfunction()

district_enable_overlay_depth()
