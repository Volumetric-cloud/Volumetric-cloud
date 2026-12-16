# GStreamer plugins for TMIV (Test-model MPEG Immersive Video)

* Recommended OS is Linux (Ubuntu 24.04 LTS)

* The MPEG Immersive video (MIV) standard features the compression of V3C compliant immersive video content, also known as volumetric video, in which a real or virtual 3D scene is captured by multiple real or virtual cameras. It enables storage and network-agnostic distribution of immersive video content supporting playback with 6 degrees of freedom (6 DoF). Compared to a flat omnidirectional 2D video experience, MIV promises an unprecedented level of visual comfort and immersiveness. More information about MIV can be found here: https://mpeg-miv.org/index.php/overview/

## Prerequisite:

### GStreamer plugins for V3C atlas data RTP payloader and depayloader 

* RTP Payload Format for Visual Volumetric Video-based Coding (V3C) : https://datatracker.ietf.org/doc/draft-ietf-avtcore-rtp-v3c/
* Download and compile the RTP payloader and deplayloader for V3C : https://github.com/nokiatech/v3crtp
   * follow instructions in the separate repository
* Add the folder contining the compiled plugins to GST_PLUGIN_PATH (default: /usr/local/lib/x86_64-linux-gnu/nokia)
* After successfully compiling and setting up the GST_PLUGIN_PATH, type "gst-inspect-1.0 atlas" command, it will provide a list of built plugins with some details about them
```
Plugin Details:
  Name                     atlas
  Description              GStreamer RTP V3C Atlas Plug-ins
  Filename                 /usr/local/lib/x86_64-linux-gnu/nokia/libgstatlas.so
  Version                  1.0.0
  License                  BSD-3-Clause-Clear
  Source module            gst-plugins-atlas
  Binary package           GStreamer RTP V3C Atlas Plug-ins
  Origin URL               https://github.com/nokiatech

  rtpatlasdepay: RTP Atlas depayloader
  rtpatlaspay: RTP Atlas payloader

  2 features:
  +-- 2 elements
```

* Meson version 1.10.0 or higher
```
sudo apt-get install meson
```

* Ninja build system
```
sudo apt install ninja-build
```

* cmake
```
sudo apt-get install cmake
```

* GStreamer version 1.20.3 or higher
```
sudo apt-get install libgstreamer1.0-dev libgstreamer-plugins-base1.0-dev libgstreamer-plugins-bad1.0-dev gstreamer1.0-plugins-base gstreamer1.0-plugins-good gstreamer1.0-plugins-bad gstreamer1.0-plugins-ugly gstreamer1.0-libav gstreamer1.0-tools gstreamer1.0-x gstreamer1.0-gl
```

* Clone TMIV repository : https://gitlab.com/mpeg-i-visual/tmiv
* Make the following changes so that Position Independent Code (PIC) based libraries can be generated;
```
volstream@volstream:~/repo/tmiv$ git diff
diff --git a/CMakePresets.json b/CMakePresets.json
index 6faaeb44..cd9f407b 100644
--- a/CMakePresets.json
+++ b/CMakePresets.json
@@ -50,7 +50,7 @@
         }, {
             "cacheVariables": {
                 "CMAKE_CXX_COMPILER": "g++",
-                "CMAKE_CXX_FLAGS": "-Wall -Wextra -Wpedantic -Werror -Wconversion -Wshadow -Wno-maybe-uninitialized -Wold-style-cast -Wno-alloc-size-larger-than"
+                "CMAKE_CXX_FLAGS": "-fPIC -Wall -Wextra -Wpedantic -Werror -Wconversion -Wshadow -Wno-maybe-uninitialized -Wold-style-cast -Wno-alloc-size-larger-than"
             },
             "condition": {
                 "lhs": "${hostSystemName}",
diff --git a/build_dependencies.json b/build_dependencies.json
index a8e9bedf..cc637365 100644
--- a/build_dependencies.json
+++ b/build_dependencies.json
@@ -16,7 +16,8 @@
         "git_url": "https://github.com/fmtlib/fmt.git",
         "name": "FMT",
         "variables": {
-            "FMT_TEST": "OFF"
+            "FMT_TEST": "OFF",
+            "CMAKE_CXX_FLAGS": "-fPIC"
         }
     }, {
         "git_ref": "v2.3.0",

```

* Build it using the instructions mentioned in README : https://gitlab.com/mpeg-i-visual/tmiv/-/blob/master/README.md?ref_type=heads
```
python3 scripts/install.py gcc-release
```

## Installation:

* Create a folder called "tmiv" in "/opt" directory

* Copy built libraries and headers from "out/install/gcc-release" folder to "/opt/tmiv" folder

* Open pre-existing "/etc/environment" file, add/append "/opt/tmiv/lib" path to "LD_LIBRARY_PATH" environment variable
```
LD_LIBRARY_PATH=/opt/tmiv/lib
```

* Type following command to build and install plugins;
```
meson -Dbuildtype=release build
ninja -C build
ninja -C build install
```

## Post-setup

* Set GST_PLUGIN_PATH environment variable by adding/appending following entry to "/etc/environment" file;
```
GST_PLUGIN_PATH=/usr/local/lib/x86_64-linux-gnu/gstreamer-1.0
```

## Verification

* To test if everything went right, type following command to inspect installed plugins;
```
gst-inspect-1.0 tmiv
```

* The outcome of above-mentioned command should be something like following;
```
  Plugin Details:
    Name                     tmiv
    Description              GStreamer MPEG Immersive Video (MIV) reference software plugins
    Filename                 /usr/local/lib/x86_64-linux-gnu/gstreamer-1.0/libgsttmiv.so
    Version                  1.0.0
    License                  BSD-3-Clause-Clear
    Source module            gst-tmiv-plugin
    Binary package           GStreamer MPEG Immersive Video (MIV) reference software plugins
    Origin URL               https://github.com/nokiatech

    atlas-decap: Atlas Decapsulator
    atlas-encap: Atlas Encapsulator
    patch-dec: Patch decoder
    patch-gen: Patch generation

    4 features:
    +-- 4 elements
```

## Resources

* In case of unavailability of ORBBEC Femto Bolt cameras, a pre-recorded content can be streamed. A set of already captured files could be taken into use. These files contain same data as generated by ORBBEC Femto Bolt cameras.
* It is also important to note that rendering_info.json is critical as it contains camera intrinsic and extrinsic data, which helps reconstruct the object in volumetric form. Plugins like, "depth-process", "mixer" and "renderer" are dependent on this file, "rendering-info-filepath" property is used for passing the file to mentioned plugins.
* Pre-recorded content is already located at [test-data](../test-data/camera/)

## Pipelines

### Live : Need at least 1 ORBBEC Femto Bolt camera for this.
* Camera calibration must be performed before running following pipelines. That means rendering_info.json should have been generated. There is a separate application available for camera calibration, as well as for generating rendering_info.json file.

### sender pipeline

* 1 camera with atlas data pipeline:

```
sudo gst-launch-1.0 obsrc do-timestamp=1 ! queue ! videoconvert ! obdemux name=d  mixer name=m  rendering-info-filepath=/home/volstream/Downloads/open_src/rendering_info.json  d.src_depth ! queue ! glupload ! glcolorconvert ! capsfilter caps='video/x-raw(memory:GLMemory), format=(string)ARGB64'  ! depth-process effect=1 rendering-info-filepath=/home/volstream/Downloads/open_src/rendering_info.json ! tee name = t ! queue ! m.   t. ! queue !  glcolorconvert ! capsfilter caps='video/x-raw(memory:GLMemory),format=(string)RGBA' ! gldownload ! videoconvertscale method=6  sharpen=1 sharpness=1.5 ! capsfilter caps='video/x-raw,width=128,height=72,format=(string)RGBA' ! queue !  videocrop left=16 right=16 ! queue ! patch-gen ! queue ! atlas-encap ! queue ! rtpatlaspay ! udpsink host=127.0.0.1 port=5100  d.src_color ! queue  ! videoconvert ! glupload ! m.   m. ! queue !  glcolorconvert ! capsfilter caps='video/x-raw(memory:GLMemory),width=(int)960,height=(int)1440,format=(string)BGR10A2_LE' ! nvh265enc ! queue ! h265parse ! rtph265pay ! udpsink host=127.0.0.1 port=5000
```

* 4 cameras with atlas data pipeline:

```
sudo gst-launch-1.0 obsrc do-timestamp=1 device-index=0 ! queue ! videoconvert  ! obdemux name=d0  mixer name=m  rendering-info-filepath=/home/volstream/Downloads/open_src/rendering_info.json  atlas-encap name=at d0.src_depth ! queue ! glupload ! glcolorconvert ! capsfilter caps='video/x-raw(memory:GLMemory), format=(string)ARGB64'  ! depth-process device-index=0 effect=1 rendering-info-filepath=/home/volstream/Downloads/open_src/rendering_info.json ! tee name = t0 ! queue ! m.   t0. ! queue !  glcolorconvert ! capsfilter caps='video/x-raw(memory:GLMemory),format=(string)RGBA' ! gldownload ! videoconvertscale method=6  sharpen=1 sharpness=1.5 ! capsfilter caps='video/x-raw,width=128,height=72,format=(string)RGBA' ! queue !  videocrop left=16 right=16 ! queue ! patch-gen ! queue ! at.     d0.src_color ! queue  ! videoconvert ! glupload ! m. obsrc do-timestamp=1 device-index=1 ! queue ! videoconvert  ! obdemux name=d1  d1.src_depth ! queue ! glupload ! glcolorconvert ! capsfilter caps='video/x-raw(memory:GLMemory), format=(string)ARGB64'  ! depth-process device-index=1 effect=1 rendering-info-filepath=/home/volstream/Downloads/open_src/rendering_info.json ! tee name = t1 ! queue ! m.   t1. ! queue !  glcolorconvert ! capsfilter caps='video/x-raw(memory:GLMemory),format=(string)RGBA' ! gldownload ! videoconvertscale method=6  sharpen=1 sharpness=1.5 ! capsfilter caps='video/x-raw,width=128,height=72,format=(string)RGBA' ! queue !  videocrop left=16 right=16 ! queue ! patch-gen ! queue ! at.  d1.src_color ! queue  ! videoconvert ! glupload ! m. obsrc do-timestamp=1 device-index=2 ! queue ! videoconvert  ! obdemux name=d2   d2.src_depth ! queue ! glupload ! glcolorconvert ! capsfilter caps='video/x-raw(memory:GLMemory), format=(string)ARGB64'  ! depth-process device-index=2 effect=1 rendering-info-filepath=/home/volstream/Downloads/open_src/rendering_info.json ! tee name = t2 ! queue ! m.   t2. ! queue !  glcolorconvert ! capsfilter caps='video/x-raw(memory:GLMemory),format=(string)RGBA' ! gldownload ! videoconvertscale method=6  sharpen=1 sharpness=1.5 ! capsfilter caps='video/x-raw,width=128,height=72,format=(string)RGBA' ! queue !  videocrop left=16 right=16 ! queue ! patch-gen ! queue ! at. d2.src_color ! queue  ! videoconvert ! glupload ! m.  obsrc do-timestamp=1 device-index=3 ! queue ! videoconvert  ! obdemux name=d3  d3.src_depth ! queue ! glupload ! glcolorconvert ! capsfilter caps='video/x-raw(memory:GLMemory), format=(string)ARGB64'  ! depth-process device-index=3 effect=1 rendering-info-filepath=/home/volstream/Downloads/open_src/rendering_info.json ! tee name = t3 ! queue ! m.   t3. ! queue !  glcolorconvert ! capsfilter caps='video/x-raw(memory:GLMemory),format=(string)RGBA' ! gldownload ! videoconvertscale method=6  sharpen=1 sharpness=1.5 ! capsfilter caps='video/x-raw,width=128,height=72,format=(string)RGBA' ! queue !  videocrop left=16 right=16 ! queue ! patch-gen ! queue ! at.  d3.src_color ! queue  ! videoconvert ! glupload ! m.   m. ! queue !  glcolorconvert ! capsfilter caps='video/x-raw(memory:GLMemory),width=(int)1920,height=(int)2880,format=(string)BGR10A2_LE' ! nvh265enc ! queue ! h265parse ! rtph265pay ! udpsink host=127.0.0.1  port=5000  at. ! queue  ! rtpatlaspay ! udpsink host=127.0.0.1 port=5100
```

### receiver pipeline

```
sudo gst-launch-1.0 udpsrc caps="application/x-rtp,media=(string)video,clock-rate=(int)90000,encoding-name=(string)H265,payload=(int)96" port=5000 buffer-size=1524288 ! queue2 ! rtpjitterbuffer latency=500 ! rtph265depay ! h265parse  ! queue2 ! nvh265dec ! queue2 ! videoconvert ! glupload ! renderer  rendering-info-filepath=/home/volstream/Downloads/open_src/rendering_info.json ! glimagesink
```

### receiver pipeline with atlas data

```
sudo gst-launch-1.0 udpsrc caps="application/x-rtp,media=(string)application,clock-rate=(int)90000,encoding-name=(string)v3c,payload=(int)96" port=5100 buffer-size=1524288 ! queue2 ! rtpjitterbuffer latency=500 ! rtpatlasdepay ! atlas-decap  ! queue2 ! patch-dec camera-count=4 ! queue2 ! videoconvert !  queue  ! autovideosink
```


### Pre-recorded : Already recorded content can be used in this case.
* Pre-recorded content is already located at [test-data](../test-data/camera/)
* Update the filesrc location in following pipelines as per your [test-data](test-data/camera/) location.

#### sender pipeline

* 1 source:

```
sudo gst-launch-1.0 filesrc location=/home/volstream/Downloads/open_src/camera_0_CL8M84101DM.argb64 ! rawvideoparse  width=1280 height=720 format=GST_VIDEO_FORMAT_Y444_16LE framerate=30/1 ! queue ! videoconvert ! obdemux name=d  mixer name=m  rendering-info-filepath=/home/volstream/Downloads/open_src/rendering_info.json  d.src_depth ! queue ! glupload ! glcolorconvert ! capsfilter caps='video/x-raw(memory:GLMemory), format=(string)ARGB64'  ! depth-process effect=1 rendering-info-filepath=/home/volstream/Downloads/open_src/rendering_info.json ! tee name = t ! queue ! m.   t. ! queue !  glcolorconvert ! capsfilter caps='video/x-raw(memory:GLMemory),format=(string)RGBA' ! gldownload ! videoconvertscale method=6  sharpen=1 sharpness=1.5 ! capsfilter caps='video/x-raw,width=128,height=72,format=(string)RGBA' ! queue !  videocrop left=16 right=16 ! queue ! patch-gen ! queue ! atlas-encap ! queue ! rtpatlaspay ! udpsink host=127.0.0.1 port=5100  d.src_color ! queue  ! videoconvert ! glupload ! m.   m. ! queue !  glcolorconvert ! capsfilter caps='video/x-raw(memory:GLMemory),width=(int)960,height=(int)1440,format=(string)BGR10A2_LE' ! nvh265enc ! queue ! h265parse ! rtph265pay ! udpsink host=127.0.0.1 port=5000
```

* 4 sources:

```
sudo gst-launch-1.0 filesrc location=/home/volstream/Downloads/open_src/camera_0_CL8M84101DM.argb64 ! rawvideoparse  width=1280 height=720 format=GST_VIDEO_FORMAT_Y444_16LE framerate=30/1 ! queue ! videoconvert  ! obdemux name=d0  mixer name=m  rendering-info-filepath=/home/volstream/Downloads/open_src/rendering_info.json  atlas-encap name=at d0.src_depth ! queue ! glupload ! glcolorconvert ! capsfilter caps='video/x-raw(memory:GLMemory), format=(string)ARGB64'  ! depth-process device-index=0 effect=1 rendering-info-filepath=/home/volstream/Downloads/open_src/rendering_info.json ! tee name = t0 ! queue ! m.   t0. ! queue !  glcolorconvert ! capsfilter caps='video/x-raw(memory:GLMemory),format=(string)RGBA' ! gldownload ! videoconvertscale method=6  sharpen=1 sharpness=1.5 ! capsfilter caps='video/x-raw,width=128,height=72,format=(string)RGBA' ! queue !  videocrop left=16 right=16 ! queue ! patch-gen ! queue ! at.     d0.src_color ! queue  ! videoconvert ! glupload ! m. filesrc location=/home/volstream/Downloads/open_src/camera_1_CL8K14101H0.argb64 ! rawvideoparse  width=1280 height=720 format=GST_VIDEO_FORMAT_Y444_16LE framerate=30/1 ! queue ! videoconvert  ! obdemux name=d1  d1.src_depth ! queue ! glupload ! glcolorconvert ! capsfilter caps='video/x-raw(memory:GLMemory), format=(string)ARGB64'  ! depth-process device-index=1 effect=1 rendering-info-filepath=/home/volstream/Downloads/open_src/rendering_info.json ! tee name = t1 ! queue ! m.   t1. ! queue !  glcolorconvert ! capsfilter caps='video/x-raw(memory:GLMemory),format=(string)RGBA' ! gldownload ! videoconvertscale method=6  sharpen=1 sharpness=1.5 ! capsfilter caps='video/x-raw,width=128,height=72,format=(string)RGBA' ! queue !  videocrop left=16 right=16 ! queue ! patch-gen ! queue ! at.  d1.src_color ! queue  ! videoconvert ! glupload ! m. filesrc location=/home/volstream/Downloads/open_src/camera_2_CL8M84100RC.argb64 ! rawvideoparse  width=1280 height=720 format=GST_VIDEO_FORMAT_Y444_16LE framerate=30/1 ! queue ! videoconvert  ! obdemux name=d2   d2.src_depth ! queue ! glupload ! glcolorconvert ! capsfilter caps='video/x-raw(memory:GLMemory), format=(string)ARGB64'  ! depth-process device-index=2 effect=1 rendering-info-filepath=/home/volstream/Downloads/open_src/rendering_info.json ! tee name = t2 ! queue ! m.   t2. ! queue !  glcolorconvert ! capsfilter caps='video/x-raw(memory:GLMemory),format=(string)RGBA' ! gldownload ! videoconvertscale method=6  sharpen=1 sharpness=1.5 ! capsfilter caps='video/x-raw,width=128,height=72,format=(string)RGBA' ! queue !  videocrop left=16 right=16 ! queue ! patch-gen ! queue ! at. d2.src_color ! queue  ! videoconvert ! glupload ! m.  filesrc location=/home/volstream/Downloads/open_src/camera_3_CL86541004R.argb64 ! rawvideoparse  width=1280 height=720 format=GST_VIDEO_FORMAT_Y444_16LE framerate=30/1  ! queue ! videoconvert  ! obdemux name=d3  d3.src_depth ! queue ! glupload ! glcolorconvert ! capsfilter caps='video/x-raw(memory:GLMemory), format=(string)ARGB64'  ! depth-process device-index=3 effect=1 rendering-info-filepath=/home/volstream/Downloads/open_src/rendering_info.json ! tee name = t3 ! queue ! m.   t3. ! queue !  glcolorconvert ! capsfilter caps='video/x-raw(memory:GLMemory),format=(string)RGBA' ! gldownload ! videoconvertscale method=6  sharpen=1 sharpness=1.5 ! capsfilter caps='video/x-raw,width=128,height=72,format=(string)RGBA' ! queue !  videocrop left=16 right=16 ! queue ! patch-gen ! queue ! at.  d3.src_color ! queue  ! videoconvert ! glupload ! m.   m. ! queue !  glcolorconvert ! capsfilter caps='video/x-raw(memory:GLMemory),width=(int)1920,height=(int)2880,format=(string)BGR10A2_LE' ! nvh265enc ! queue ! h265parse ! rtph265pay ! udpsink host=127.0.0.1  port=5000  at. ! queue  ! rtpatlaspay ! udpsink host=127.0.0.1 port=5100
```
- File source based volumetric video sender (with atlas data) pipeline graph
![File source based volumetric video sender (with atlas data) pipeline graph](volstream_tmiv_sender.png)

### receiver pipeline
```
sudo gst-launch-1.0 udpsrc caps="application/x-rtp,media=(string)video,clock-rate=(int)90000,encoding-name=(string)H265,payload=(int)96" port=5000 buffer-size=1524288 ! queue2 ! rtpjitterbuffer latency=500 ! rtph265depay ! h265parse  ! queue2 ! nvh265dec ! queue2 ! videoconvert ! glupload ! renderer  rendering-info-filepath=/home/volstream/Downloads/open_src/rendering_info.json ! glimagesink
```
- File source based volumetric video receiver pipeline graph
![File source based volumetric video receiver pipeline graph](volstream_tmiv_receiver.png)

### receiver pipeline with atlas data
```
sudo gst-launch-1.0 udpsrc caps="application/x-rtp,media=(string)application,clock-rate=(int)90000,encoding-name=(string)v3c,payload=(int)96" port=5100 buffer-size=1524288 ! queue2 ! rtpjitterbuffer latency=500 ! rtpatlasdepay ! atlas-decap  ! queue2 ! patch-dec camera-count=4 ! queue2 ! videoconvert !  queue  ! autovideosink
```
- File source based volumetric video receiver (with atlas data) pipeline graph
![File source based volumetric video receiver (with atlas data) pipeline graph](volstream_tmiv_receiver_atlas.png)
