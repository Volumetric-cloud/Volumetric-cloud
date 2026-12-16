add_executable (test test.cc)
target_link_libraries (test PRIVATE miv-import synth glm::glm-header-only)
install (TARGETS test RUNTIME DESTINATION .)
