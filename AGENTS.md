# AGENTS.md

Agent instructions for this repository. Project: Lyapunov fractal generators
(C++20, no dependencies beyond a libc with `getopt()`).

## Programs

- `lyapunov` – the fractal generator (PPM/3df output; `-t help` lists the types)
- `gen-ab-sequences`, `gen_zoom`, `gen_poses` – helper tools (see README)
- `scripts/cube_tour.py` – renders perspective tours of image window poses
  (reads `gen_poses` output; PIL)
- `scripts/warp_theta.py` – plots the twist/swirl warp rotation angle
  theta(r) as SVG (repeatable `-t <deg>[,radius]` / `-s <deg>[,radius][,decay]`
  curves; requires matplotlib)

## Build

CMake, C++20, any g++-compatible toolchain (on Windows: MSYS2/MinGW, on
Linux: g++/clang++).

- MinGW builds link the dynamic libstdc++ from the toolchain directory:
  that directory must be on PATH **for building AND for running** the
  binaries.
- Keep the build warning-free (unused parameter names are commented out,
  e.g. `/*frame*/`, to document the interface).
- Older MinGW libstdc++ versions lack P0408 operators
  (`string + string_view`, `const char* + string_view`): build such
  strings with explicit `std::string(...)` conversions.
- The shared modules are built as the static library `lyapunovlib`;
  `lyapunov` and `gen_poses` link it. OpenMP is a compile flag on the
  library and a link flag on the executables (Windows/MinGW branch);
  the library is installed with its public headers
  (`install()` in CMakeLists.txt).

## Code layout and conventions

- The fractal computation lives in the static library `lyapunovlib`;
  shared code goes into the library, not into `lyapunov.cc`.
  `lyapunov.cc` is the CLI driver (getopt, help text, output-mode
  orchestration, file streams, the post-frame command).
  Output modes that combine multiple existing renderings may be
  implemented in the CLI driver without introducing a new FractalType.
  Future GUI programs link `lyapunovlib` too.
- One topic per module: `fractal_params.hh/.cc` (the FractalParams struct:
  dimensions, max_iter, sequence, d/e, color-map range, filename
  patterns), `fractal_type.hh/.cc` (all fractal types; helpers in the
  anonymous namespace of `fractal_type.cc`), `grid.hh/.cc` (the --grid
  overlay), `file_writer.hh/.cc` (PPM/3df writers), `fonts/fonts.cc`
  (built-in font data).
- Non-trivial template code is not inlined into headers: declarations in
  `*.hh`, definitions in `*.hxx`, explicit instantiations for the pixel
  types (RGB, uint8_t) in the matching `*.cc` (`render.cc`,
  `draw-rgb.cc`); `render.hh/.hxx` renders one frame, `draw.hh/.hxx`
  holds the drawing primitives.
- `SimpleFractalType` subclasses override the inline `per_line`/`per_pixel`
  hooks; window-moving types are `FlightPath` subclasses used via `Flight`
  (a static base plus the path).
- Construction goes through the factories `make_fractal_type()` /
  `make_flight_path()` (`std::unique_ptr`, `std::string_view` type, throws
  `std::invalid_argument` for unknown types and invalid parameters – no
  out-parameters).
- Coding style is defined in `.clang-format` (tabs; braces on their own line
  for functions, classes and control statements; left pointer alignment;
  140 columns). The repo is not fully clang-format-clean (the code mixes
  dense operator spacing `a*b` with spaced `a + b`, manually aligned
   help-text/case blocks); keep new code consistent with the surroundings.
- Casts in new code: function-style (`int(x)`, `double(y)`), never C-style
  (`(int)x`); omit the cast when an implicit conversion suffices.
- Small focused functions; comments only for non-obvious math (state the
  formula, not the trivial code).
- Comments use C++ style (`//`); the repo still contains some legacy
  `/* */` comments – do not add new ones. Exception: unused parameter
  names are commented out inline as `/*name*/` (a `//` there would comment
  out the rest of the line).

## Adding a new fractal type (checklist)

1. Class in `fractal_type.hh` + implementation in `fractal_type.cc`
   (parameter validation in the constructor/factory, as above)
2. `case` in `make_fractal_type()` (and `make_flight_path()` for
   `FlightPath` types – used by `gen_poses`)
3. Help text in `lyapunov.cc` – it is mirrored 1:1 in the README "Running"
   section; **update both**
4. README: bullet in the "Fractal types" list + an "Examples" section with
   an illustration (GIF: 160x160, 25 fps, ffmpeg `palettegen`/`paletteuse`;
   window tours: `gen_poses` + `scripts/cube_tour.py` -> mp4) and link it
5. New **warp** (window distortion, usable via `-w` with every flight
   type): class implementing `Warp::warp(u, v, ...)` in `fractal_type.hh`,
   working in normalized window coordinates (u = column/b.size horizontal,
   v = line/a.size vertical, both in [0,1]), `case` in `make_warp()`,
   help text + README "Warps" bullet. Warps are applied in
   `Flight::per_pixel` before the pose mapping; they must not change the
   result when their amplitude is 0 (bit-exact). Rotation/scale-style warps
   must **explicitly `return`** for the zero-parameter case: arithmetic
   like `0.5 + (u-0.5)` is NOT bit-exact `u` in floating point – that is
   why `TwistWarp`/`SwirlWarp` guard on `twist == 0.0` and `MobiusWarp`
   on `tx == 0 && ty == 0`.
   Animation (`-A`, CLI) is set via `Warp::set_animated()` (factory
   `make_warp(…, animated)`); a new warp should support it by scaling its
   main effect with `anim_factor(frame, frameCount)` (ramp 0 → full over
   the animation) – or, like `WavyWarp`, by the more natural phase sweep
   (360 degrees, seamless loop for integer frequencies). Documented
   exceptions that reject `-A`: `zoom` (already animated) and `inversion`
   (no sensible ramp).

## Adding a new output mode

* Not every new rendering mode requires a new `FractalType`.
  If a feature combines multiple existing renderings, consider
  implementing it as an output-mode function in `lyapunov.cc`
  instead of introducing a new `FractalType` subclass.
* Reuse existing fractal types and rendering infrastructure
  wherever possible.
* Document the new mode in both the CLI help text and README.
  Keep the descriptions consistent, including supported output
  formats, output filenames and parameter semantics.
* Reject unsupported output formats explicitly.
* Restore modified global parameters and output settings after
  rendering, including when an exception occurs.
* Add tests for output dimensions, filenames, supported formats
  and unchanged behavior of existing rendering modes.

## Naming of committed media (`img/`)

- fractal animations: `anim-<type>-<sequence>.gif`
- window tours: `<type>-<variant>-tour.mp4` / `<type>-<variant>.mp4`
- warp examples: `warp-<name>-<sequence>.png` (one per warp in the README
  "Warps" section; rendered at 512x512, scaled down to 50% = 256x256)
- theta plot: `warp-theta-example.svg` (via `scripts/warp_theta.py`)
- MP4 animations always embed the generation parameters as metadata
  (`title` + `comment`), added by a lossless remux (`-c copy`, no
  re-encode), e.g.
  `ffmpeg -y -i in.mp4 -c copy -metadata title="Lyapunov 6sides flight, sequence AACBBC, 1536 frames" -metadata comment="lyapunov -W 3840 -H 2160 -f 1536 -i 400 -t 6sides -p 1,1 -s AACBBC -x 3.1 -X 3.9 -y 3.1 -Y 3.9 -z 3.1 -Z 3.9 (build 8b3e2c3, lock-on early break); downscale 1920x1080 lanczos; 25 fps" out.mp4`
  (comment = full `lyapunov` command line + build/optimization notes +
  post-processing such as downscale/fps)

## Verification workflow

- Render small frames (e.g. 32x32, `-f 4`) and compare bit-exactly
  (hash compare); for math changes cross-check against an independent
  Python implementation before scaling up.
- Before changing `Flight`/`FlightPath`/`Warp` code: rebuild the previous
  binary and keep it (e.g. `lyapunov-baseline.exe` in the temp build
  area); after the change, render the same command lines with both
  binaries and byte-compare (all flight types, single frame and
  animation). Chaotic output amplifies 1-ULP differences, so
  "visually the same" is NOT acceptable.
- `gen_poses` is the source of truth for window poses; the tour rendering
  must stay driven by pose files (no duplicate path math in Python).
- Never write generated output into the repository; use a temp directory.
  Encoded previews (GIF/MP4) need ffmpeg on PATH.
- Windows/PowerShell gotchas: `> file` redirection writes UTF-16 (Python:
  `open(..., encoding="utf-16")`); write multi-line Python to a `.py` file;
  `Select-Object -First` can break native-command pipelines (exit -1, a
  test artifact, not a bug).
- Keep `TODO.md` updated when identifying technical debt or explicitly deferred improvements.

## Git

- Commit only when explicitly asked; keep commits small and descriptive.
- The user edits files (especially `README.md`) between turns – re-read a
  file before modifying it, do not assume the last state you saw.

## Known latent bugs (deliberately unfixed)

- `tvals[32][5]`/`tnext[32]` overflow for `OMP_NUM_THREADS > 32`
