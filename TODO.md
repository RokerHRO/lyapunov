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

## Documentation

- [ ] **Keep README and CLI help synchronized**

  Ensure that new command-line options, fractal types and output modes
  are documented consistently in both places.
