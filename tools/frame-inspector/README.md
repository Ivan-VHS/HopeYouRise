# HopeYouRise Frame Inspector

A dependency-free local UI for inspecting image frames produced by the HopeYouRise CPU renderer.

## Run

Open `index.html` in a modern browser. Choose or drop a PNG, JPEG, WebP, BMP or GIF frame. The file is decoded locally in the browser; it is not uploaded.

## What it does

- Shows the actual source dimensions, format and file size.
- Fits the frame to the available preview area and supports 10–800% zoom.
- Samples RGBA values at the pointer and copies a normalized hexadecimal color.
- Shows transparency with a checkerboard and draws a pixel grid at high zoom.
- Exports the loaded source frame as PNG.
- Supports keyboard zoom controls while the canvas is focused: `+`, `-`, `0` (fit) and `1` (100%).

This is an optional inspection tool, not an editor or a GUI dependency of the headless engine runtime.
