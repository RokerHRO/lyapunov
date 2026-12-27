# TODO

This file tracks planned improvements and known technical debt that are
not currently being addressed.

Items should describe concrete goals rather than prescribe an implementation
unless the implementation approach has already been agreed upon.

## Technical debt / Refactoring

- [ ] **Remove global rendering state**

  Refactor the rendering pipeline to avoid dependencies on global variables
  such as `fractal_params`, `fractal_type` and `outfile`.

  Pass rendering parameters, the fractal type and output configuration
  explicitly to the relevant functions.

  This would also make it easier to reuse rendering functionality from
  different output modes without temporarily modifying global state.

- [ ] **Improve output handling**

  Decouple image generation from output filename management.

  Rendering functions should ideally accept their output destination
  explicitly instead of relying on the global `outfile` variable.

## Testing

- [ ] **Add automated tests for output modes**

  Cover image dimensions, output filenames, supported output formats
  and error handling.

- [ ] **Add geometry tests for FlightPath implementations**

  Verify that coordinate transformations and window poses produce
  the expected positions in the ABC parameter space.

- [ ] **Add geometric consistency tests for threeplanes**

  Verify that the three generated cross-sections share identical
  pixel values along their common axes:

  - AB and AC: compare the middle column (A axis).
  - AB and BC: compare the middle row (B axis).
  - AC and BC: compare the middle row of AC with the middle column
    of BC (C axis), accounting for the different image orientations.

  Use odd image dimensions to ensure that the center is represented
  by an exact pixel row or column.

  These tests should verify the geometric consistency of the
  `WindowPose` definitions and `scale_pose()` implementation.

## Documentation

- [ ] **Keep README and CLI help synchronized**

  Ensure that new command-line options, fractal types and output modes
  are documented consistently in both places.
