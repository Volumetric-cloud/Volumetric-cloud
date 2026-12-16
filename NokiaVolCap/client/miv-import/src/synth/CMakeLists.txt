cmake_minimum_required (VERSION 3.10)

set (SOURCES
    include/synth/defs.hh
    include/synth/color.hh
    include/synth/image.hh
    src/defs.cc
    src/color.cc
    src/image.cc
)

add_library (synth STATIC ${SOURCES})
target_link_libraries (synth PRIVATE glm::glm-header-only)
target_include_directories (synth 
    PUBLIC 
        include 
    PRIVATE 
        ${DEPS_DIR}/include
)
if (NOT MSVC AND NOT ANDROID)
    target_link_libraries (synth PUBLIC pthread)
endif ()
target_compile_definitions (synth PRIVATE _CRT_SECURE_NO_WARNINGS)
set_target_properties (synth PROPERTIES CXX_STANDARD 17)
