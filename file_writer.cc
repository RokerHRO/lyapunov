#include "file_writer.hh"

#include <cstddef>

namespace
{

uint8_t get(const std::vector<std::vector<uint8_t>>& img, const int x, const int y,
	const unsigned width, const unsigned height, const int z)
{
	if (unsigned(y) >= height || unsigned(x) >= width)
		return 0;
	return img[size_t(z)][size_t(y) * width + unsigned(x)];
}

}

void write_ppm(FILE* out, const std::vector<RGB>& img, const unsigned width, const unsigned height,
	const std::string& comment)
{
	fprintf(out, "P6\n%s\n%u %u 255\n", comment.c_str(), width, height);
	for (unsigned y = 0; y < height; ++y)
		fwrite(&img[size_t(y) * width], sizeof(RGB), width, out);
	fflush(out);
}

void write_3df_header(FILE* out, const unsigned width, const unsigned height, const unsigned depth)
{
	fputc(int(width >> 8), out);
	fputc(int(width & 255), out);
	fputc(int(height >> 8), out);
	fputc(int(height & 255), out);
	fputc(int(depth >> 8), out);
	fputc(int(depth & 255), out);
}

void write_3df_frame(FILE* out, const std::vector<std::vector<uint8_t>>& img,
	const unsigned width, const unsigned height)
{
	for (int y = 0; y < int(height); ++y)
		for (int x = 0; x < int(width); ++x)
		{
			unsigned sum = 0;
			for (int z = 0; z < 3; ++z)
				for (int dy = -1; dy <= 1; ++dy)
					for (int dx = -1; dx <= 1; ++dx)
						sum += get(img, x + dx, y + dy, width, height, z);
			fputc(int(sum / 27), out);
		}
}
