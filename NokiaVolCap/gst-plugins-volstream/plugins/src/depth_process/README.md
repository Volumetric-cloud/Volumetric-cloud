### Single pipeline
gst-launch-1.0.exe  multifilesrc  location="..\\resources\\test-data\\random\\tampere0.bgra" ! videoparse width=1280 height=720 format=GST_VIDEO_FORMAT_ARGB64 framerate=30/1 ! demux name=demux demux.src_color ! queue ! autovideosink demux.src_depth ! queue ! glupload  ! depth-process rendering-info-filepath=rendering_info_tampere.json effect=1 ! gldownload ! autovideosink

### To test erosion/dilation filter
gst-launch-1.0.exe filesrc location=orgdepth.png ! pngdec ! imagefreeze  ! videoconvert  ! glupload !  depth-process effect=2  ! gldownload ! autovideosink
gst-launch-1.0.exe  multifilesrc  location="..\\resources\\test-data\\random\\tampere0.bgra" ! videoparse width=1280 height=720 format=GST_VIDEO_FORMAT_ARGB64 framerate=30/1 ! demux name=demux demux.src_color ! queue ! autovideosink demux.src_depth ! queue ! glupload  !  depth-process effect=2 !  depth-process effect=1 rendering-info-filepath=rendering_info_tampere.json !  gldownload ! autovideosink

### To test ellipse culling
gst-launch-1.0.exe multifilesrc location=..\\resources\\test-data\\espoo-data\\multi-cam-out\\120frames\\cam0_120_frames.argb64 ! videoparse width=1280 height=720 format=GST_VIDEO_FORMAT_ARGB64 framerate=30/1 ! demux name=demux demux.src_color ! queue ! autovideosink demux.src_depth ! queue ! glupload !  depth-process effect=1 rendering-info-filepath=rendering_info.json  !   gldownload !  autovideosink


