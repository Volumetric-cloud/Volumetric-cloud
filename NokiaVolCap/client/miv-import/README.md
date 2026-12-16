# miv-import

This is a Unity plugin for importing MIV bitstreams and base64-encoded NAL units.

## Dependencies and requirements

* C++20
* [fmt](https://github.com/fmtlib/fmt/) (download manually, for example [v9.1.0](https://github.com/fmtlib/fmt/releases/tag/9.1.0))
* [glm](https://github.com/g-truc/glm) (Git submodule)
* [TMIV](https://gitlab.com/mpeg-i-visual/tmiv.git) (Git submodule)

glm and TMIV are expected to be checked out as Git submodules.

You need to manually compile and install fmt library to "miv-import/deps" subdirectory (use CMAKE_INSTALL_PREFIX={path}/miv-import/deps). After fmt gets installed, you would see installed headers in "miv-import/deps/include" and CMake package configuration files ("fmt-config.cmake") in "miv-import/deps/lib/cmake/fmt".
Note that build the **INSTALL** project present in the solution in "Release" mode.


## Compiling on Windows

1. Create a build subdirectory and run CMake from inside it: `cmake ..`

2. Open the Visual Studio solution (or other generated project file).

3. Build the **INSTALL** project in "Release" mode. The output binaries will be placed in the "miv-import/dist" subdirectory.

4. Copy "miv-import.dll" to "packages/com.nokia.volstream-receiver/Runtime/Plugins/x86_64".
