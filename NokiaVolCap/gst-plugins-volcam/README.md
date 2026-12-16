# GStreamer plugins for ORBBEC and K4A cameras

* Note that ORBBEC specific plugins have been tested only with Femto Bolt model from ORBBEC. Therefore it is not guaranteed that it would work with other ORBBEC camera models.
* Recommended OS is Linux (Ubuntu 24.04 LTS)

## Prerequisite:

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

## Installation:

* Download ORBBEC SDK version 2 (https://github.com/orbbec/OrbbecSDK_v2) : Version 2.6.3 was used at the time of development (https://github.com/orbbec/OrbbecSDK_v2/releases/tag/v2.6.3)
* Copy ORBBEC SDK folder to /opt directory and rename it to OrbbecSDK
* Run following command, (located in "shared" folder of OrbbecSDK), which makes SDK access USB devices;
```
sudo ./install_udev_rules.sh
```

* Download and install only and only following debian packages (mind the version) from https://packages.microsoft.com/ubuntu/18.04/prod/pool/main/libk/ , https://packages.microsoft.com/ubuntu/18.04/prod/pool/main/k/k4a-tools/ and https://ftp.debian.org/debian/pool/main/libs/libsoundio/
```
sudo dpkg -i libk4a1.4_1.4.1_amd64.deb
sudo dpkg -i libk4a1.4-dev_1.4.1_amd64.deb
sudo dpkg -i libsoundio1_1.1.0-1_amd64.deb
sudo dpkg -i k4a-tools_1.4.1_amd64.deb
sudo dpkg -i libk4abt1.1_1.1.2_amd64.deb
sudo dpkg -i libk4abt1.1-dev_1.1.2_amd64.deb
```

* Download 99-k4a.rules script from https://github.com/microsoft/Azure-Kinect-Sensor-SDK/blob/develop/scripts/99-k4a.rules
* Run following command to access K4A cameras without being in superuser mode;
```
sudo cp 99-k4a.rules /etc/udev/rules.d/
```

* Open pre-existing "/etc/environment" file, add/append "/opt/OrbbecSDK/lib:/usr/lib/x86_64-linux-gnu/libk4a1.4" to "LD_LIBRARY_PATH" environment variable
```
LD_LIBRARY_PATH=/opt/OrbbecSDK/lib:/usr/lib/x86_64-linux-gnu/libk4a1.4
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
gst-inspect-1.0 volcam
```

* The outcome of above-mentioned command should be something like following;
```
    Plugin Details:
        Name                     volcam
        Description              GStreamer Volumetric Video Camera Plugins
        Filename                 /usr/local/lib/x86_64-linux-gnu/gstreamer-1.0/libgstvolcam.so
        Version                  1.0.0
        License                  BSD-3-Clause-Clear
        Source module            gst-plugins-volcam
        Binary package           GStreamer Volumetric Video Camera Plugins
        Origin URL               https://github.com/nokiatech

        k4ademux: Kinect for Azure camera data demuxer
        k4asrc: Kinect for Azure camera source element
        obdemux: ORBBEC camera data demuxer
        obsrc: ORBBEC camera source element based on ORBBEC SDK V2

        4 features:
            +-- 4 elements
```

## Usage:

### After successfully installing the plugins, following 4 plugins will be found
* obsrc : This plugin reads video frames from ORBBEC cameras (e.g. Femto Bolt) and makes them available for gstreamer
* obdemux : Each video frame is a combination of RGB and Depth data, this plugin splits RGB and Depth data into separate channels for further processing
* k4asrc : This plugin reads video frames from K4A cameras
* k4ademux : Each video frame is a combination of RGB, Depth data and Body map (optional), this plugin splits RGB, Depth data and Body map (optional) into separate channels

### Commands to test the plugins

* ORBBEC Femto Bolt camera
```
gst-launch-1.0 obsrc ! obdemux name=d d.src_depth ! queue ! videoconvert ! autovideosink d.src_color ! queue ! videoconvert ! autovideosink
```
- ORBBEC Femto Bolt camera plugin pipeline graph
![ORBBEC Femto Bolt camera plugin pipeline graph](volcam_orbbec_femto_bolt.png)

* K4A (Kinect for Azure) camera
```
gst-launch-1.0 k4asrc ! k4ademux name=d d.src_color ! queue  ! videoconvert ! autovideosink  d.src_depth ! queue ! videoconvert ! autovideosink
```
- K4A camera plugin pipeline graph
![K4A camera plugin pipeline graph](volcam_k4a.png)

* K4A (Kinect for Azure) camera with body tracking
```
gst-launch-1.0 k4asrc body-map=1 ! k4ademux name=d d.src_color ! queue  ! videoconvert ! autovideosink  d.src_depth ! queue ! videoconvert ! autovideosink d.src_body ! queue ! videoconvert ! autovideosink
```
- K4A camera (with body tracking) plugin pipeline graph
![K4A camera (with body tracking) plugin pipeline graph](volcam_k4a_body_track.png)
