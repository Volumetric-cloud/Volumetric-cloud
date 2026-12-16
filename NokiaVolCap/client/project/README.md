# VolStream Client (Unity Project)

## Notes

- The GStreamer binary directory should be in `PATH`. That is, you should be able to run `gst-inspect-1.0` from the command prompt.
- Backgrounding the app (e.g., Alt-Tab) will pause the stream, and the stream will be resumed when the app comes back to the foreground.

## Controls

| Key    | Description                  |
|--------|------------------------------|
| WASD   | Camera movement (hold RMB)   |
| E      | Move upward     (hold RMB)   |
| Q      | Move downward   (hold RMB)   |
| R      | Reload stream                |
| F      | Toggle frame freeze          |
| 1...4  | Set number cameras to render |
| F11    | Toggle full screen mode      |
| Alt-F4 | Quit                         |

Mouse controls:

- Hold the right mouse button to turn camera and enable motion with the WASD/EQ keys.
- Hold down the middle mouse button to temporarily activate fly-around mode.
- Holding the left mouse button accelerates camera movement.
- Mouse wheel changes the camera FOV.

## Orbit mode

When "Orbit" is enabled in Renderer Settings, the mouse controls work differently. Hold down the left or right mouse button to change the camera position:

- Hold down the left mouse button and drag the mouse to orbit the camera around the object.
- Hold down the right mouse button and drag up/down to move the object position vertically. Dragging left/right moves the orbit position closer/farther from the object.
