cmake_minimum_required(VERSION 3.16)
project(CherryAVPPlayground C CXX)
set(CMAKE_CXX_STANDARD 11)
if(NOT EMSCRIPTEN)
    message(FATAL_ERROR "Configure with emcmake cmake")
endif()

foreach(codec WAV FLAC ALAC MP3 AAC M4A AMR ADPCM G711 G722 OPUS VORBIS OGG MFCC BFCC SWR AFE_3A AFE_3A_NS_FIXED)
    set(CONFIG_CHERRYAVP_${codec} ON)
endforeach()
include(../../cherryavp.cmake)

add_executable(cherryavp_web ../audio_codec_encode_stream_demo.c decoder.c features.c afe.c resample.c ../tlsf/tlsf.c ../tlsf/tlsf_port.c)
target_include_directories(cherryavp_web PRIVATE ../tlsf ${KISSFFT_DIR})
target_link_libraries(cherryavp_web PRIVATE CherryAVP)
target_link_options(cherryavp_web PRIVATE
    -sINVOKE_RUN=0 -sFORCE_FILESYSTEM=1 -sMODULARIZE=1 -sEXPORT_NAME=CherryAVP -sENVIRONMENT=worker
    -sALLOW_MEMORY_GROWTH=1 -sINITIAL_MEMORY=33554432
    "-sEXPORTED_FUNCTIONS=['_main','_malloc','_free','_decode','_extract','_spectrogram','_afe_process','_resample','_avp_bits_convert_interleaved','_avp_channel_convert_interleaved']"
    "-sEXPORTED_RUNTIME_METHODS=['ccall','callMain','FS']"
)
foreach(asset index.html logo.jpg app.js style.css worker.js)
    configure_file(${asset} ${asset} COPYONLY)
endforeach()

find_package(Python3 REQUIRED COMPONENTS Interpreter)
add_custom_target(offline ALL
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/bundle.py ${CMAKE_CURRENT_BINARY_DIR}
    DEPENDS cherryavp_web
    VERBATIM
)
