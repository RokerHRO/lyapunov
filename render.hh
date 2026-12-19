#ifndef RENDER_HH
#define RENDER_HH

#include <cstddef>
#include <vector>

#include "fractal_type.hh"

// will be called by render_lyapunov() after each completed line, with the
// number of completed lines and the total line count.
// can be set to another function, e.g. to show progress bar etc.
// default: points to a function that just print the progress to stderr.
extern void (*render_progress)(int current, int total);

// public interface: render one frame of the Lyapunov fractal into a row-major
// pixel buffer of size_t(width) * height pixels (ai = row, bi = column)
template<class PXL>
void render_lyapunov(std::vector<PXL>& img, const FractalParams& params, const FractalType& ftype, unsigned frame);

#endif // RENDER_HH
