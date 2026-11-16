#ifndef FILE_WRITER_HH
#define FILE_WRITER_HH

#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "rgb.hh"

void write_ppm(FILE* out, const std::vector<RGB>& img, unsigned width, unsigned height, const std::string& comment);
void write_3df_header(FILE* out, unsigned width, unsigned height, unsigned depth);
void write_3df_frame(FILE* out, const std::vector<std::vector<uint8_t>>& img, unsigned width, unsigned height);

#endif // FILE_WRITER_HH
