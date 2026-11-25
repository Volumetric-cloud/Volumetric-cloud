add_subdirectory (synth)    # utility library

set (CMAKE_PREFIX_PATH ${DEPS_DIR}/lib/cmake/fmt)
find_package (fmt)

set (SOURCES    
    miv-import.cc
    patchdata.cc
    patchdata.hh
    tmiv.cc
    tmiv.hh
    utils.hh
    utils.cc
)

include (cmake/tmiv.cmake)  # sources for TMIV Common/MivBitstream libraries

add_library (miv-import SHARED ${SOURCES})

set_target_properties (miv-import PROPERTIES CXX_STANDARD 20)
target_compile_definitions (miv-import PRIVATE 
    MIV_IMPORT_EXPORTING 
    GLM_ENABLE_EXPERIMENTAL
    _SILENCE_ALL_MS_EXT_DEPRECATION_WARNINGS
)
target_link_directories (miv-import PRIVATE ${DIST_DIR}/lib)
target_link_libraries (miv-import PRIVATE 
    glm::glm-header-only
    fmt::fmt
    synth
)
target_include_directories (miv-import 
    PUBLIC 
        ${CMAKE_SOURCE_DIR}/include
    PRIVATE
        ${DEPS_DIR}/include
        ${TMIV_INCDIRS}
)

install (TARGETS miv-import RUNTIME DESTINATION .)
