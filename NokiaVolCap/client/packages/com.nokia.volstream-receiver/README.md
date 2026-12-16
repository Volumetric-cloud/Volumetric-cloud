# VolStream Receiver

Common assets for creating a VolStream receiver in Unity.

## Overview

This package contains a native GStreamer plugin for 64-bit Windows, and C# scripts and Unity shaders for receiving, decoding, and rendering the real-time volumetric video stream. Additionally, common supporting assets like a configuration GUI are provided. Only the Unity built-in render pipelines is supported.

The video stream is received with GStreamer. The actual GStreamer pipeline is created using the pipeline description string included in the content metadata, or as a fallback, a built-in hardcoded pipeline is used.

Each video frame in the stream contains a "packed atlas": multiple views of the captured object from different angles, laid out in a grid. Half of the frame contains color information and the other half depth information. For example, if there are four cameras capturing the scene, a video frame might look like this:

```
+----------+----------+
|  Color1  |  Color2  |
+----------+----------+     
|  Color3  |  Color4  |
+----------+----------+     
|  Depth1  |  Depth2  |
+----------+----------+     
|  Depth3  |  Depth4  |
+----------+----------+     
```

The actual layout of these patches is determined by the stream metadata.

Whenever GStreamer has decoded a new video frame, `GstVolStreamPipeline` is notified and it makes a copy of the frame into a Unity `Texture2D`. That copy is then used for further processing and ultimately rendering as a point cloud.

The depth values are used when un-projecting the patch pixels into 3D coordinates. The camera projections and view transformations are part of the stream metadata.

## Configuring the stream

*StreamControl.cs* keeps track of the current state of the stream and locates local video files that are available for playback.

*AppConfig.cs* parses and stores the contents of *rendering_info.json*. The encoded metadata inside an SDP file is parsed using the miv-import plugin. The current stream configuration (`StreamConfig`) is available as a static member of `AppConfig` for all scripts to access.

## VolStreamObjectRenderer

`VolStreamObjectRenderer` is used with the Unity built-in render pipeline to draw the VolStream point cloud. It is a component that is attached to the GameObject that represents the point cloud.

The component creates a Unity `CommandBuffer` and attaches it to the chosen Unity camera. The command buffer draws the currently visible parts of the point cloud. The command buffer is updated every frame to match the Unity camera view parameters by an `ObjectUpdater` component attached to the camera.
