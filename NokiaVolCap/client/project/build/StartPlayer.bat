@echo off
setlocal

cd /d "%~dp0"

set "GSTREAMER_1_0_ROOT_X86_64=%~dp0gstreamer"
set "GSTREAMER_1_0_ROOT_MSVC_X86_64=%~dp0gstreamer"
set "PATH=%~dp0gstreamer\bin;%PATH%"
set "GST_PLUGIN_PATH_1_0="
set "GST_PLUGIN_SYSTEM_PATH_1_0=%~dp0gstreamer\lib\gstreamer-1.0"
set "GST_PLUGIN_SCANNER=%~dp0gstreamer\libexec\gstreamer-1.0\gst-plugin-scanner.exe"
set "GST_REGISTRY=%~dp0gstreamer\registry.bin"

start "" "%~dp0volstream-desktop.exe"

endlocal
