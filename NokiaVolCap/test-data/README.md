# Test Data

## camera

This directory contains test data for streaming volumetric content via GStreamer pipelines using [gst-plugins-volstream](../gst-plugins-volstream/README.md). The data simulates a volumetric capture setup with four pre-calibrated cameras.

* ARGB64 Files (7z compressed) : Four 7z-compressed files containing raw ARGB64 data. These files were recorded using four ORBBEC Femto Bolt cameras positioned around a scene.

* rendering_info.json : Contains intrinsic and extrinsic parameters for each camera, along with other setup configuration settings. This file was generated during the camera calibration process. It gives an example of a file syntax and structure that needs to be created by the calibration process.

## local

This directory contains test data for playing volumetric content using the Unity-based [client](../client/README.md) application.

* MP4 File : A composite video file containing data from all four cameras.

* volumetric_video_info.json : Contains intrinsic and extrinsic parameters for each camera, along with other setup configuration settings. This file was generated during the camera calibration process.
