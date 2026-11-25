# Unit Tests covering plugins in gst-plugins-volstream

In our system and the way GStreamer supports unit testing, a Gstreamer plugin is the basic entity which can be tested independently.
We are mostly interested in plugin's behaviour on certain input data, not in any other functions a plugin consists of.
If the produced output data from plugin is consistent and satisfying its functionality, we believe the plugin is working correctly, this is the basis of unit testing.
Unit tests can be built with same Visual Studio solution as gst-inspect-volstream (gst-plugins-volstream.sln in build folder).
Once successfully compiled the unit tests, the executable gets created in gst-plugins-vs/build/unit-tests folder.

Launching unit-tests.exe results in following, number of unit tests might vary;
```
|----------------------------------------|
|          Unit Tests Results            |
|----------------------------------------|
    depth-process effect=0 : SUCCESS
    depth-process effect=1 : SUCCESS
    depth-process effect=2 : SUCCESS
    depth-process effect=3 : SUCCESS
    depth-process effect=4 : SUCCESS
    depth-process effect=5 : SUCCESS
    depth-process effect=6 : SUCCESS
    depth-process effect=7 : SUCCESS
    depth-process effect=8 : SUCCESS

|----------------------------------------|
```
