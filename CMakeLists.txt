cmake_minimum_required(VERSION 3.16)

if(POLICY CMP0091)
  cmake_policy(SET CMP0091 NEW)
endif()

project(UVC_CLI VERSION 0.1.0 LANGUAGES C CXX)

option(UVC_ENABLE_PREVIEW "Build the OpenCV preview window" OFF)

if(UVC_ENABLE_PREVIEW AND WIN32)
  message(FATAL_ERROR "UVC_ENABLE_PREVIEW is not supported on Windows")
endif()

if(WIN32)
  if(NOT VCPKG_INSTALLED_DIR OR NOT VCPKG_TARGET_TRIPLET)
    message(FATAL_ERROR "Configure with the windows-vcpkg CMake preset")
  endif()

  set(_vcpkg_triplet_dir "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}")
  find_path(LIBUSB_INCLUDE_DIR libusb.h
    PATHS "${_vcpkg_triplet_dir}/include/libusb-1.0"
    NO_DEFAULT_PATH
  )
  find_library(LIBUSB_LIBRARY_RELEASE NAMES libusb-1.0
    PATHS "${_vcpkg_triplet_dir}/lib"
    NO_DEFAULT_PATH
  )
  find_library(LIBUSB_LIBRARY_DEBUG NAMES libusb-1.0
    PATHS "${_vcpkg_triplet_dir}/debug/lib"
    NO_DEFAULT_PATH
  )

  if(NOT LIBUSB_INCLUDE_DIR OR NOT LIBUSB_LIBRARY_RELEASE)
    message(FATAL_ERROR "vcpkg did not install the libusb dependency")
  endif()
  if(NOT LIBUSB_LIBRARY_DEBUG)
    set(LIBUSB_LIBRARY_DEBUG "${LIBUSB_LIBRARY_RELEASE}")
  endif()

  add_library(LibUSB::LibUSB UNKNOWN IMPORTED GLOBAL)
  set_target_properties(LibUSB::LibUSB PROPERTIES
    INTERFACE_INCLUDE_DIRECTORIES "${LIBUSB_INCLUDE_DIR}"
    IMPORTED_CONFIGURATIONS "Debug;Release;RelWithDebInfo;MinSizeRel"
    IMPORTED_LOCATION_DEBUG "${LIBUSB_LIBRARY_DEBUG}"
    IMPORTED_LOCATION_RELEASE "${LIBUSB_LIBRARY_RELEASE}"
    IMPORTED_LOCATION_RELWITHDEBINFO "${LIBUSB_LIBRARY_RELEASE}"
    IMPORTED_LOCATION_MINSIZEREL "${LIBUSB_LIBRARY_RELEASE}"
  )
else()
  find_package(PkgConfig REQUIRED)
  pkg_check_modules(LIBUSB REQUIRED IMPORTED_TARGET libusb-1.0)
  add_library(LibUSB::LibUSB INTERFACE IMPORTED GLOBAL)
  set_property(TARGET LibUSB::LibUSB PROPERTY
    INTERFACE_LINK_LIBRARIES PkgConfig::LIBUSB
  )
endif()

add_subdirectory(third_party/libuvc)

add_executable(libuvc_util
  src/libuvc_util.c
)

target_link_libraries(libuvc_util PRIVATE LibUVC::UVCStatic)

if(UVC_ENABLE_PREVIEW)
  find_package(OpenCV CONFIG REQUIRED COMPONENTS core highgui imgcodecs imgproc)

  target_sources(libuvc_util PRIVATE src/preview.cpp)
  target_link_libraries(libuvc_util PRIVATE ${OpenCV_LIBS})
  target_include_directories(libuvc_util PRIVATE ${OpenCV_INCLUDE_DIRS})
  target_compile_definitions(libuvc_util PRIVATE UVC_CLI_HAS_PREVIEW=1)
  target_compile_features(libuvc_util PRIVATE cxx_std_11)
endif()

if(APPLE)
  target_compile_options(libuvc_util PRIVATE -Wall -Wextra -Wpedantic)
endif()
