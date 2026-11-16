#ifndef GRID_HH
#define GRID_HH

#include <string>
#include <vector>

#include "draw.hh"
#include "fractal_params.hh"
#include "fractal_type.hh"
#include "rgb.hh"

enum GridSize { GridDense, GridMedium, GridSparse };

struct GridOptions
{
	const Font* font = nullptr;
	GridSize size = GridMedium;
	RGB fg{ 0xFF, 0xFF, 0xFF };
	RGB bg{ 0x00, 0x00, 0x00 };

	[[nodiscard]] static GridOptions parse(const std::string& spec);
};

void draw_grid(std::vector<RGB>& img, const FractalParams& params, const FractalType& fractal_type,
	bool warped, const GridOptions& options);

#endif // GRID_HH
