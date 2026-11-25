cmake_minimum_required (VERSION 3.14 FATAL_ERROR)

project (miv-import LANGUAGES CXX)

# NOTE:
#	You must manually build `fmt` (e.g., https://github.com/fmtlib/fmt/releases/tag/9.1.0)
# 	and install it to /deps/ (note FMT_DIR below). Other dependencies are included as 
#   submodules.

set (DEPS_DIR   ${CMAKE_SOURCE_DIR}/deps)
set (FMT_DIR    ${DEPS_DIR}/lib/cmake/fmt)
set (DIST_DIR   ${CMAKE_SOURCE_DIR}/dist)

set (CMAKE_INSTALL_PREFIX       ${DIST_DIR})
set (CMAKE_INSTALL_LIBDIR       ${CMAKE_SOURCE_DIR}/dist/lib)
set (CMAKE_INSTALL_INCLUDEDIR   ${CMAKE_SOURCE_DIR}/dist/include)

add_subdirectory (deps/glm)
add_subdirectory (src)
if (TARGET miv-import AND NOT ANDROID)
    add_subdirectory (test)
endif ()
