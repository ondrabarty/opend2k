# Direct3D 12 shaders: compiles src/render3d/shaders.hlsl to DXBC with fxc at build time and
# embeds the blobs (<build>/generated/shaders_dxbc.inc, D2K_HAVE_DXBC=1; render3d/shader_blobs.cpp).
#   D2K_DXBC=AUTO (default): on Windows, when fxc is found; elsewhere off (no D3D12 there)
#   D2K_DXBC=ON: required (configure fails without fxc);  D2K_DXBC=OFF: never
#   D2K_FXC=<path>: the fxc executable (otherwise searched in PATH, the Windows SDK, VULKAN_SDK)
# Without DXBC a Windows build still has 3D: render3d/gpu.cpp then asks SDL for a device that
# takes the build's formats (SPIR-V -> Vulkan). fxc from the Windows SDK signs the DXBC itself
# (dxbc.dll next to it); so does fxc >= 1.8.2502 (built-in validator).
set(D2K_DXBC "AUTO" CACHE STRING "Compile the 3D shaders to DXBC with fxc (AUTO / ON / OFF)")
set_property(CACHE D2K_DXBC PROPERTY STRINGS AUTO ON OFF)

function(d2k_dxbc_shaders target)
    if(D2K_DXBC STREQUAL "OFF" OR (D2K_DXBC STREQUAL "AUTO" AND NOT WIN32))
        return()
    endif()
    set(_hints "")
    if(WIN32)
        if(DEFINED ENV{WindowsSdkVerBinPath})  # set inside a VS developer prompt
            list(APPEND _hints "$ENV{WindowsSdkVerBinPath}/x64")
        endif()
        set(_pf86 "ProgramFiles(x86)")
        foreach(_root "$ENV{${_pf86}}" "$ENV{ProgramFiles}")
            if(_root)
                file(GLOB _kits LIST_DIRECTORIES true "${_root}/Windows Kits/10/bin/10.*")
                list(SORT _kits COMPARE NATURAL ORDER DESCENDING)  # newest SDK first
                foreach(_k IN LISTS _kits)
                    list(APPEND _hints "${_k}/x64")
                endforeach()
            endif()
        endforeach()
    endif()
    if(DEFINED ENV{VULKAN_SDK})
        list(APPEND _hints "$ENV{VULKAN_SDK}/Bin" "$ENV{VULKAN_SDK}/bin")
    endif()
    find_program(D2K_FXC NAMES fxc HINTS ${_hints} DOC "fxc (DirectX Shader Compiler) for the DXBC shaders")
    if(NOT D2K_FXC)
        if(D2K_DXBC STREQUAL "ON")
            message(FATAL_ERROR "D2K_DXBC=ON but fxc was not found (install the Windows SDK or set D2K_FXC)")
        endif()
        message(STATUS "3D shaders: fxc not found - no DXBC (Direct3D 12); the 3D mode uses Vulkan (SPIR-V)")
        return()
    endif()
    message(STATUS "3D shaders: DXBC via ${D2K_FXC}")
    set(_src "${CMAKE_SOURCE_DIR}/src/render3d/shaders.hlsl")
    set(_out "${CMAKE_BINARY_DIR}/generated/shaders_dxbc.inc")
    add_custom_command(OUTPUT "${_out}"
        COMMAND "${CMAKE_COMMAND}" "-DFXC=${D2K_FXC}" "-DSRC=${_src}" "-DOUT=${_out}"
                -P "${CMAKE_SOURCE_DIR}/cmake/EmbedDXBC.cmake"
        DEPENDS "${_src}" "${CMAKE_SOURCE_DIR}/cmake/EmbedDXBC.cmake"
        COMMENT "Compiling the 3D shaders to DXBC (fxc)"
        VERBATIM)
    target_sources(${target} PRIVATE "${_out}")
    target_include_directories(${target} PRIVATE "${CMAKE_BINARY_DIR}/generated")
    target_compile_definitions(${target} PRIVATE D2K_HAVE_DXBC=1)
endfunction()
