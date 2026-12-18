# FLTK preview GUI

This minimal single-frame preview client uses the public `lyapunovlib` API.
Its widgets are created in C++ rather than Fluid, keeping the example free of
generated UI sources. It uses APIs available in both FLTK 1.3 and 1.4.

On Debian/Ubuntu, install FLTK development files:

```sh
sudo apt install libfltk1.3-dev
```

Configure and build the optional GUI target from the repository root:

```sh
cmake -S . -B build -DLYAPUNOV_BUILD_FLTK_GUI=ON
cmake --build build --target lyapunov-fltk
```

The regular build does not require FLTK; the GUI option is off by default.
