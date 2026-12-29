# FLTK preview GUI

This minimal single-frame preview client uses the public `lyapunovlib` API.
Its widgets are created in C++ rather than Fluid, keeping the example free of
generated UI sources. It uses APIs available in both FLTK 1.3 and 1.4. The
resizable preview supports optional size synchronization, grid rendering,
editable X/Y/Z ranges and D/E parameters, and click-to-zoom, recenter, or
zoom-out actions. Rendered images are displayed at 1:1 pixel size; scrollbars
appear when the image is larger than the preview area. Dragging pans the
coordinate range and rerenders it when the drag ends. The command-line button
shows a matching `lyapunov` invocation, and the save button writes the current
render as a PPM image. A progress bar reports completed lines out of the total
while rendering.

On Debian/Ubuntu, install FLTK development files:

```sh
sudo apt install libfltk1.3-dev
```

Build and install the library once from the repository root, then configure the
GUI as a separate project. The GUI build links the installed library without
rebuilding it:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target lyapunovlib
cmake --install build --prefix "$PWD/install" --component Development

cmake -S gui/fltk -B build-fltk -DCMAKE_PREFIX_PATH="$PWD/install"
cmake --build build-fltk --target lyapunov-fltk
```

Run `build-fltk/lyapunov-fltk` to start the preview client. The regular build
does not require FLTK; the in-tree GUI option is off by default.
