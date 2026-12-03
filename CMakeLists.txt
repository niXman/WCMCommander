cmake_minimum_required(VERSION 3.16)

set(WCM_VERSION "0.20.0" CACHE STRING "WCM Commander upstream version")
set(WCM_REVISION "0" CACHE STRING "WCM Commander packaging revision")

project(wcm VERSION ${WCM_VERSION} LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_MODULE_PATH ${PROJECT_SOURCE_DIR}/cmake)

set(WCM_DEP_VARIANT "shared" CACHE STRING "Dependency link mode: shared or static")
set_property(CACHE WCM_DEP_VARIANT PROPERTY STRINGS shared static)
if ( NOT WCM_DEP_VARIANT STREQUAL "shared" AND NOT WCM_DEP_VARIANT STREQUAL "static" )
    message(FATAL_ERROR "WCM_DEP_VARIANT must be shared or static (got '${WCM_DEP_VARIANT}')")
endif()

option(WCM_ENABLE_ASAN "Build with AddressSanitizer" OFF)
option(WCM_ENABLE_UBSAN "Build with UndefinedBehaviorSanitizer" OFF)

string(REPLACE "." ";" _wcm_ver_parts "${WCM_VERSION}")
list(LENGTH _wcm_ver_parts _wcm_ver_n)
if ( _wcm_ver_n LESS 3 )
    message(FATAL_ERROR "WCM_VERSION must look like MAJOR.MINOR.PATCH (got '${WCM_VERSION}')")
endif()
list(GET _wcm_ver_parts 0 WCM_VERSION_MAJOR)
list(GET _wcm_ver_parts 1 WCM_VERSION_MINOR)
list(GET _wcm_ver_parts 2 WCM_VERSION_PATCH)
set(WCM_VERSION_BUILD "${WCM_REVISION}")
set(WCM_FILEVERSION_CSV
    "${WCM_VERSION_MAJOR},${WCM_VERSION_MINOR},${WCM_VERSION_PATCH},${WCM_VERSION_BUILD}")
set(WCM_VERSION_FULL "${WCM_VERSION}-${WCM_REVISION}")

message(STATUS "WCM version ${WCM_VERSION_FULL} (deps=${WCM_DEP_VARIANT})")

add_subdirectory(src)
