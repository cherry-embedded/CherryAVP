#
# Copyright (c) 2026, sakumisu
#
# SPDX-License-Identifier: Apache-2.0
#
cmake_minimum_required(VERSION 3.18)

if(HPM_SDK_BASE)
include(${CMAKE_CURRENT_LIST_DIR}/cherryavp.cmake)

if(TARGET CherryAVP)
    set_target_properties(CherryAVP PROPERTIES EXCLUDE_FROM_ALL TRUE)
endif()

if(CONFIG_CHERRYAVP_AFE_3A AND CONFIG_CHERRYAVP_WEBRTC_OVERRIDE)
    if(NOT CONFIG_CHERRYAVP_AFE_3A_AEC_FIXED)
        list(APPEND CHERRYAVP_TARGET_SRC
            ${CMAKE_CURRENT_SOURCE_DIR}/dsp_acc/hpmicro/webrtc_aec_core.c
            ${CMAKE_CURRENT_SOURCE_DIR}/dsp_acc/hpmicro/webrtc_aec_rdft.c
        )
    endif()
    if(CONFIG_CHERRYAVP_AFE_3A_NS_FIXED)
        list(APPEND CHERRYAVP_TARGET_SRC ${CMAKE_CURRENT_SOURCE_DIR}/dsp_acc/hpmicro/webrtc_nsx_core.c)
    endif()
    list(APPEND CHERRYAVP_TARGET_SRC
        ${CMAKE_CURRENT_SOURCE_DIR}/dsp_acc/hpmicro/webrtc_complex_bit_reverse.c
        ${CMAKE_CURRENT_SOURCE_DIR}/dsp_acc/hpmicro/webrtc_complex_fft.c
        ${CMAKE_CURRENT_SOURCE_DIR}/dsp_acc/hpmicro/webrtc_min_max_operations.c
        ${CMAKE_CURRENT_SOURCE_DIR}/dsp_acc/hpmicro/webrtc_spl_sqrt.c
        ${CMAKE_CURRENT_SOURCE_DIR}/dsp_acc/hpmicro/webrtc_spl_sqrt_floor.c
    )
endif()

if(NOT CONFIG_CHERRYAVP_CUSTOM_ALLOC)
    sdk_src(port/hpmicro/avp_alloc.c)
endif()

sdk_src(${CHERRYAVP_TARGET_SRC})
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    sdk_link_libraries(m)
endif()
sdk_compile_definitions(${CHERRYAVP_TARGET_PUBLIC_DEFINITION})
sdk_inc(${CHERRYAVP_TARGET_PUBLIC_INCLUDE})

# Source properties are directory-scoped. Mirror file-specific definitions
# into the SDK library directory as well as the standalone CherryAVP target.
foreach(src IN LISTS CHERRYAVP_TARGET_SRC)
    get_source_file_property(defs "${src}" COMPILE_DEFINITIONS)
    if(defs)
        set_property(SOURCE "${src}" TARGET_DIRECTORY ${HPM_SDK_LIB}
            APPEND PROPERTY COMPILE_DEFINITIONS ${defs})
    endif()
endforeach()

# Keep private settings scoped to CherryAVP sources instead of propagating
# them to applications and unrelated middleware.
set_property(SOURCE ${CHERRYAVP_TARGET_SRC} TARGET_DIRECTORY ${HPM_SDK_LIB}
    APPEND PROPERTY COMPILE_DEFINITIONS ${CHERRYAVP_TARGET_PRIVATE_DEFINITION})
set_property(SOURCE ${CHERRYAVP_TARGET_SRC} TARGET_DIRECTORY ${HPM_SDK_LIB}
    APPEND PROPERTY INCLUDE_DIRECTORIES ${CHERRYAVP_TARGET_PRIVATE_INCLUDE})
set_property(SOURCE ${CHERRYAVP_TARGET_SRC} TARGET_DIRECTORY ${HPM_SDK_LIB}
    APPEND PROPERTY COMPILE_OPTIONS ${CHERRYAVP_TARGET_PRIVATE_OPTIONS})

endif()
