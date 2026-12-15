project(libuvc VERSION 0.0.8 LANGUAGES C)

file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/include/libuvc")
configure_file(
  include/libuvc/libuvc_config.h.in
  "${CMAKE_CURRENT_BINARY_DIR}/include/libuvc/libuvc_config.h"
)

add_library(uvc_static STATIC
  src/ctrl-gen.c
  src/ctrl.c
  src/device.c
  src/diag.c
  src/frame.c
  src/init.c
  src/misc.c
  src/stream.c
)
add_library(LibUVC::UVCStatic ALIAS uvc_static)

target_include_directories(uvc_static PUBLIC
  "${CMAKE_CURRENT_SOURCE_DIR}/include"
  "${CMAKE_CURRENT_BINARY_DIR}/include"
)
target_link_libraries(uvc_static PRIVATE LibUSB::LibUSB)