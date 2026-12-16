# VolStream Unity Client

| Directory | Description |
|-----------|-------------|
| gst-unity-bridge | Patch file for GStreamer Unity Bridge
| miv-import | Unity plugin for parsing a V3C bitstream and converting the contained V3C patches into a simpler array of patches suitable for rendering. |
| packages | Unity package that bundles together GStreamer Unity Bridge, miv-import, rendering resources, and supporting scripts. |
| project | Unity project for desktop PC platforms (targeting Windows). |

## Dependencies

Follow the instructions below to install the required dependencies. Building and installation only verified for Windows.

### 1. GStreamer

1. The GStreamer development files (headers and libraries) are required for compiling GStreamer Unity Bridge. Install both the runtime and development packages available at https://gstreamer.freedesktop.org/download/.

2. After installing the GStreamer packages, add the GStreamer "bin" directory to your `PATH` environment variable, for instance:

```
C:\gstreamer\1.0\msvc_x86_64\bin
```

The `GSTREAMER_1_0_ROOT_X86_64` environment variable should also be set:

```
C:\gstreamer\1.0\msvc_x86_64
```

### 2. GStreamer Unity Bridge

1. Apply the patch file "gst-unity-bridge-d08860e.patch" inside the gst-unity-bridge directory. This contains two changes: it adds a function that sets up a GStreamer pipeline based on a pipeline description string, and enables copying textures with 16-bit color channels when using the D3D11 graphics backend. The patch also addresses a couple of Unity 2022.3 compatibility issues where the upstream sources are using obsolete Unity APIs.

```
 git apply ..\gst-unity-bridge-patch\gst-unity-bridge-d08860e.patch
```

2. Open the Visual Studio solution "gst-unity-bridge\Plugin\GUB\Project\Windows\GstUnityBridge.sln".

3. Check the linker settings in the GstUnityBridge and DvbCssWc projects. They should be as following or based on your GStreamer installation path.

* DvbCssWc project's include directories
```
C:\gstreamer\1.0\msvc_x86_64\lib\glib-2.0\include
C:\gstreamer\1.0\msvc_x86_64\include\glib-2.0
C:\gstreamer\1.0\msvc_x86_64\include\gstreamer-1.0
%(AdditionalIncludeDirectories)
```

* DvbCssWc project's linker additional dependencies
```
C:\gstreamer\1.0\msvc_x86_64\lib\glib-2.0.lib
%(AdditionalDependencies)
C:\gstreamer\1.0\msvc_x86_64\lib\gstreamer-1.0.lib
C:\gstreamer\1.0\msvc_x86_64\lib\gobject-2.0.lib
C:\gstreamer\1.0\msvc_x86_64\lib\gio-2.0.lib
C:\gstreamer\1.0\msvc_x86_64\lib\gmodule-2.0.lib
C:\gstreamer\1.0\msvc_x86_64\lib\gstnet-1.0.lib
```

* GstUnityBridge project's include directories
```
C:\gstreamer\1.0\msvc_x86_64\lib\glib-2.0\include
C:\gstreamer\1.0\msvc_x86_64\include\glib-2.0
C:\gstreamer\1.0\msvc_x86_64\include\gstreamer-1.0
%(AdditionalIncludeDirectories)
```

* GstUnityBridge project's linker additional dependencies
```
DvbCssWc.lib
C:\gstreamer\1.0\msvc_x86_64\lib\glib-2.0.lib
%(AdditionalDependencies)
C:\gstreamer\1.0\msvc_x86_64\lib\gstreamer-1.0.lib
C:\gstreamer\1.0\msvc_x86_64\lib\gobject-2.0.lib
C:\gstreamer\1.0\msvc_x86_64\lib\gio-2.0.lib
C:\gstreamer\1.0\msvc_x86_64\lib\gmodule-2.0.lib
C:\gstreamer\1.0\msvc_x86_64\lib\gstnet-1.0.lib
C:\gstreamer\1.0\msvc_x86_64\lib\gstvideo-1.0.lib
C:\gstreamer\1.0\msvc_x86_64\lib\libgstpbutils-1.0.dll.a
C:\gstreamer\1.0\msvc_x86_64\lib\gstapp-1.0.lib
```

4. Build the solution, make sure that is is a "Release" build. Because later when Unity application is built, it builds to "Release" mode by default.

5. Copy the built libraries (GstUnityBridge.dll and DvbCssWc.dll) from "gst-unity-bridge\Plugin\GUB\Build\Release\x86_64" to  "gst-unity-bridge\Unity\Assets\Plugins\GstUnityBridge\x86_64".

6. "gst-unity-bridge\Unity\Assets\GstUnityBridge" and "gst-unity-bridge\Unity\Assets\Plugins" are copied into the folder "packages\com.nokia.volstream-receiver\Runtime\

### 3. miv-import plugin

Follow the instructions in [miv-import/README.md](miv-import/README.md).

### 4. Unity project

1. Open "project" folder with Unity Editor, build it into any newly created folder e.g. "build". To verify that build has been successfully done, a pre-recorded content (volumetric_video.mp4 file + volumetric_video_info.json file) can be copied from [test-data](../test-data/local/) to "project\build\volstream-desktop_Data\StreamingAssets" folder.

2. Launch unity app called "volstream-desktop" located in "build" folder, click on "Stream" button, you can see "volumetric_video" in the drop-down menu, select it, the pre-recorded content will start playing, as shown in the picture below;

![volumetric video local playback](volumetric-local-playback.png)

3. The client application does not offer support for receving streamed content, but can be extended to do so. The user is responsible for implementing the support should they need it.

4. Under "Renderer" button, more settings are available to tune quality of visual experience.

## Licenses

This project is licensed under the BSD-3-Clause-Clear license. 

[gst-unity-bridge-patch](gst-unity-bridge-patch) is licensed under the GNU Lesser General Public License v3.0.