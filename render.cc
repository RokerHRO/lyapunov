#include "render.hxx"

namespace {
	void print_progress_to_stderr(int current, int total)
	{
		fprintf(stderr, "\r%4d of %4d   ", current, total);
	}
}

void (*render_progress)(int current, int total) = &print_progress_to_stderr;

template void render_lyapunov<RGB>(std::vector<RGB>&, const FractalParams&, const FractalType&, unsigned frame);
template void render_lyapunov<uint8_t>(std::vector<uint8_t>&, const FractalParams&, const FractalType&, unsigned frame);
