#include "grid.hh"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <stdexcept>
#include <utility>

#include "string_case.hh"

namespace
{

// round the raw step up to a "nice" step (1, 2 or 5 times a power of ten)
double grid_step(const double raw)
{
	const double p = pow(10.0, floor(log10(raw)));
	for (const double m : {1.0, 2.0, 5.0})
		if (raw <= m * p)
			return m * p;
	return 10.0 * p;
}

std::string grid_label(const double value, const int decimals)
{
	char buf[32];
	snprintf(buf, sizeof(buf), "%.*f", decimals, value);
	return buf;
}

// a or b as a linear function of the continuous pixel position (px, py):
// value = c0 + gx*px + gy*py
struct GridField
{
	double c0, gx, gy;

	double value_at(const double px, const double py) const { return c0 + gx*px + gy*py; }

	// A linear function over a rectangle reaches its extrema at a corner.
	std::pair<double, double> range(const double pxlo, const double pxhi, const double pylo, const double pyhi) const
	{
		double lo = value_at(pxlo, pylo), hi = lo;
		for (const auto& p : {std::pair{pxhi, pylo}, std::pair{pxlo, pyhi}, std::pair{pxhi, pyhi}})
		{
			const double v = value_at(p.first, p.second);
			lo = std::min(lo, v);
			hi = std::max(hi, v);
		}
		return {lo, hi};
	}
};

// intersect the line field(px, py) = value with the window rectangle
bool grid_line_endpoints(const GridField& field, const double value,
		const double pxlo, const double pxhi, const double pylo, const double pyhi,
		double& x0, double& y0, double& x1, double& y1)
{
	const double v = value - field.c0;
	constexpr double EPS = 1e-12;
	double pts[2][2];
	int n = 0;
	if (n < 2 && std::abs(field.gy) > EPS)
		for (const double px : {pxlo, pxhi})
		{
			const double py = (v - field.gx*px) / field.gy;
			if (py >= pylo && py <= pyhi)
			{
				pts[n][0] = px;
				pts[n][1] = py;
				++n;
			}
		}
	if (n < 2 && std::abs(field.gx) > EPS)
		for (const double py : {pylo, pyhi})
		{
			const double px = (v - field.gy*py) / field.gx;
			if (px >= pxlo && px <= pxhi)
			{
				pts[n][0] = px;
				pts[n][1] = py;
				++n;
			}
		}
	if (n < 2)
		return false;
	x0 = pts[0][0]; y0 = pts[0][1];
	x1 = pts[1][0]; y1 = pts[1][1];
	return true;
}

enum GridLabelPosition { LabelLeft, LabelBottom, LabelTop };
enum GridAxis { AxisA, AxisB };

void draw_grid_line_labeled(std::vector<RGB>& img, const int W, const int H,
		const double x0, const double y0, const double x1, const double y1,
		const std::string* text, const GridLabelPosition label_position, const RGB& fg,
		const GridOptions& options)
{
	draw_line(img, W, H, int(x0), int(y0), int(x1), int(y1), fg);
	if (!text)
		return;
	const int label_width = int(text->size()) * int(options.font->width);
	const int label_height = int(options.font->height);
	int lx, ly;
	if (label_position == LabelLeft)
	{
		const bool left = x0 <= x1;
		lx = int(left ? x0 : x1) + 2;
		ly = int(left ? y0 : y1) - label_height / 2;
	}
	else if (label_position == LabelBottom)
	{
		const bool bottom = y0 >= y1;
		lx = int(bottom ? x0 : x1) - label_width / 2;
		ly = int(bottom ? y0 : y1) - label_height - 2;
	}
	else
	{
		const bool top = y0 <= y1;
		lx = int(top ? x0 : x1) + 2;
		ly = int(top ? y0 : y1) + 1;
	}
	lx = std::clamp(lx, 1, W - label_width - 1);
	ly = std::clamp(ly, 1, H - label_height - 1);
	draw_shaded_text(img, W, H, lx, ly, *text, fg, options.bg, *options.font);
}

void draw_grid_value_lines(std::vector<RGB>& img, const int W, const int H, const GridField& f,
		const double lo, const double hi, const double step, const int decimals,
		const GridLabelPosition label_position, const RGB& fg, const GridOptions& options)
{
	const double pxlo = -0.5, pxhi = W - 0.5, pylo = -0.5, pyhi = H - 0.5;
	const int n_first = int(ceil(lo / step - 1e-9));
	const int n_last = int(floor(hi / step + 1e-9));

	int label_stride = 1;
	const int n_lines = n_last - n_first + 1;
	if (label_position == LabelLeft)
	{
		const int label_height = int(options.font->height);
		label_stride = std::max(1, (label_height * n_lines + H - 1) / H);
	}
	else
	{
		const std::string first_label = grid_label(n_first * step, decimals);
		const std::string last_label = grid_label(n_last * step, decimals);
		const int label_width = int(std::max(first_label.size(), last_label.size())) * int(options.font->width);
		label_stride = std::max(1, (label_width * n_lines + W - 1) / W);
	}

	for (int n = n_first; n <= n_last; ++n)
	{
		const double value = n * step;
		double x0, y0, x1, y1;
		if (!grid_line_endpoints(f, value, pxlo, pxhi, pylo, pyhi, x0, y0, x1, y1))
			continue;
		const std::string text = grid_label(value, decimals);
		draw_grid_line_labeled(img, W, H, x0, y0, x1, y1,
			(n - n_first) % label_stride ? nullptr : &text, label_position, fg, options);
	}
}

// tileable types map each parameter to one full sine/cosine period.
void draw_grid_sinus_axis(std::vector<RGB>& img, const int W, const int H, const GridAxis axis,
		const double center, const double radius, const double lo, const double hi,
		const double step, const int decimals, const GridLabelPosition label_position, const RGB& fg,
		const GridOptions& options)
{
	const double pos_lo = -0.5, pos_hi = (axis == AxisA ? H : W) - 0.5;
	const int n_first = int(ceil(lo / step - 1e-9));
	const int n_last = int(floor(hi / step + 1e-9));

	const int label_stride = [&] {
		const int n_lines = 2 * (n_last - n_first + 1);
		if (label_position == LabelLeft)
		{
			const int label_height = int(options.font->height);
			return std::max(1, (label_height * n_lines + H - 1) / H);
		}
		const std::string first_label = grid_label(n_first * step, decimals);
		const std::string last_label = grid_label(n_last * step, decimals);
		const int label_width = int(std::max(first_label.size(), last_label.size())) * int(options.font->width);
		return std::max(1, (label_width * n_lines + W - 1) / W);
	}();

	for (int n = n_first; n <= n_last; ++n)
	{
		const double value = n * step;
		const double target = (value - center) / radius;
		if (target < -1.0 - 1e-9 || target > 1.0 + 1e-9)
			continue;
		const double target_clamped = std::clamp(target, -1.0, 1.0);
		const double scale = axis == AxisA ? H : W;
		double angles[2] = {
			axis == AxisA ? asin(target_clamped) : acos(target_clamped),
			axis == AxisA ? M_PI - asin(target_clamped) : 2*M_PI - acos(target_clamped)
		};
		if (angles[0] * scale / (2*M_PI) < pos_lo)
			angles[0] += 2*M_PI;
		if (angles[0] > angles[1])
			std::swap(angles[0], angles[1]);
		const std::string text = grid_label(value, decimals);
		double last = -1e30;
		for (const double angle : angles)
		{
			const double pos = angle * scale / (2*M_PI);
			if (pos < pos_lo || pos > pos_hi || pos - last < 1e-9)
				continue;
			last = pos;
			double x0, y0, x1, y1;
			if (axis == AxisA)
			{
				x0 = -0.5; y0 = pos; x1 = W - 0.5; y1 = pos;
			}
			else
			{
				x0 = pos; y0 = -0.5; x1 = pos; y1 = H - 0.5;
			}
			draw_grid_line_labeled(img, W, H, x0, y0, x1, y1,
				(n - n_first) % label_stride == 0 ? &text : nullptr, label_position, fg, options);
		}
	}
}

RGB parse_hex_color(const std::string& text)
{
	if (text.size() != 7 || text[0] != '#')
		throw std::invalid_argument("Invalid grid color \"" + text + "\" (expected #RRGGBB).");
	for (size_t i = 1; i < text.size(); ++i)
		if (!isxdigit(uint8_t(text[i])))
			throw std::invalid_argument("Invalid grid color \"" + text + "\" (expected #RRGGBB).");
	return RGB{
		uint8_t(std::stoul(text.substr(1, 2), nullptr, 16)),
		uint8_t(std::stoul(text.substr(3, 2), nullptr, 16)),
		uint8_t(std::stoul(text.substr(5, 2), nullptr, 16))
	};
}

} // namespace

GridOptions GridOptions::parse(const std::string& spec)
{
	GridOptions options;
	options.font = fonts.cbegin()->second;

	if (spec.empty())
		return options;

	std::vector<std::string> tokens;
	std::string token;
	for (const char ch : spec + ',')
	{
		if (ch == ',')
		{
			tokens.push_back(token);
			token.clear();
		}
		else
			token += ch;
	}
	if (tokens.size() > 4)
		throw std::invalid_argument("Grid specification \"" + spec + "\" has too many parameters (max: font,size,fg,bg).");
	for (size_t i = 0; i < tokens.size(); ++i)
	{
		const std::string& value = tokens[i];
		if (value.empty())
			throw std::invalid_argument("Grid parameter " + std::to_string(i + 1) + " of \"" + spec + "\" is empty.");
		switch (i)
		{
			case 0:
			{
				const auto font = fonts.find(value);
				if (font == fonts.end())
					throw std::invalid_argument("Invalid grid font \"" + value + "\" (allowed: " + font_names() + ").");
				options.font = font->second;
				break;
			}
			case 1:
				switch (case_hash(value))
				{
					case "dense"_case: options.size = GridDense; break;
					case "medium"_case: options.size = GridMedium; break;
					case "sparse"_case: options.size = GridSparse; break;
					default:
						throw std::invalid_argument("Invalid grid size \"" + value + "\" (allowed: dense, medium, sparse).");
				}
				break;
			case 2: options.fg = parse_hex_color(value); break;
			case 3: options.bg = parse_hex_color(value); break;
		}
	}
	return options;
}

void draw_grid(std::vector<RGB>& img, const FractalParams& fractal_params, const FractalType& fractal_type,
	const bool warped, const GridOptions& options)
{
	switch (case_hash(fractal_type.name()))
	{
		case "plain"_case: [[fallthrough]];
		case "circle"_case: [[fallthrough]];
		case "zoom"_case: [[fallthrough]];
		case "tileable"_case: [[fallthrough]];
		case "tileable-loop"_case: [[fallthrough]];
		case "six_side"_case: [[fallthrough]];
		case "wander"_case: [[fallthrough]];
		case "rotor"_case: break;
		default: return;
	}
	if (warped)
		return;

	const int W = int(fractal_params.b.size), H = int(fractal_params.a.size);
	const double pxlo = -0.5, pxhi = W - 0.5, pylo = -0.5, pyhi = H - 0.5;

	bool flight = false, tileable = false;
	switch (case_hash(fractal_type.name()))
	{
		case "six_side"_case: [[fallthrough]];
		case "wander"_case: [[fallthrough]];
		case "rotor"_case: flight = true; break;
		case "tileable"_case: [[fallthrough]];
		case "tileable-loop"_case: tileable = true; break;
		default: break;
	}

	const auto abc_at = [&](const double px, const double py, double& a, double& b, double& c)
	{
		switch (case_hash(fractal_type.name()))
		{
			case "zoom"_case:
			{
				const auto& zoom = static_cast<const Zoom&>(fractal_type);
				zoom.window_ab((px + 0.5) / W - 0.5, (py + 0.5) / H - 0.5, a, b);
				break;
			}
			case "six_side"_case: [[fallthrough]];
			case "wander"_case: [[fallthrough]];
			case "rotor"_case:
			{
				const unsigned side = H > W ? H : W;
				const double u = (px + 0.5 + (side - W) / 2) / side;
				const double v = (py + 0.5 + (side - H) / 2) / side;
				const auto& flight_type = static_cast<const Flight&>(fractal_type);
				flight_type.window_ab(u, v, a, b);
				c = flight_type.window_c(u, v);
				break;
			}
			default:
				a = fractal_params.a.min + (fractal_params.a.max-fractal_params.a.min) * (py + 0.5) / H;
				b = fractal_params.b.min + (fractal_params.b.max-fractal_params.b.min) * (px + 0.5) / W;
				break;
		}
		if (!flight)
			c = 0.0;
	};

	auto make_field = [&](const int which) -> GridField
	{
		double v0[3], v1[3], v2[3];
		abc_at(0, 0, v0[0], v0[1], v0[2]);
		abc_at(1, 0, v1[0], v1[1], v1[2]);
		abc_at(0, 1, v2[0], v2[1], v2[2]);
		return {v0[which], v1[which] - v0[which], v2[which] - v0[which]};
	};
	const GridField fa = tileable ? GridField{} : make_field(0);
	const GridField fb = tileable ? GridField{} : make_field(1);
	const GridField fc = flight ? make_field(2) : GridField{};

	std::pair<double, double> ra, rb;
	if (tileable)
	{
		ra = { std::min(fractal_params.a.min, fractal_params.a.max), std::max(fractal_params.a.min, fractal_params.a.max) };
		rb = { std::min(fractal_params.b.min, fractal_params.b.max), std::max(fractal_params.b.min, fractal_params.b.max) };
	}
	else
	{
		ra = fa.range(pxlo, pxhi, pylo, pyhi);
		rb = fb.range(pxlo, pxhi, pylo, pyhi);
	}
	const auto rc = fc.range(pxlo, pxhi, pylo, pyhi);

	const int target = options.size == GridDense ? 40 : options.size == GridSparse ? 8 : 12;
	const double span = std::max(ra.second - ra.first, rb.second - rb.first);
	const double step = grid_step(span / target);
	const int decimals = std::max(0, int(ceil(-log10(step) - 1e-9)));

	const RGB fg_b{ uint8_t(options.fg.r/2), options.fg.g, options.fg.b };
	const RGB fg_c{ options.fg.r, uint8_t(options.fg.g/2), options.fg.b };

	if (flight)
		draw_grid_value_lines(img, W, H, fc, rc.first, rc.second, step, decimals, LabelTop, fg_c, options);
	if (tileable)
	{
		draw_grid_sinus_axis(img, W, H, AxisB, (fractal_params.b.min + fractal_params.b.max) / 2,
			(fractal_params.b.max - fractal_params.b.min) / 2, rb.first, rb.second, step, decimals, LabelBottom, fg_b, options);
		draw_grid_sinus_axis(img, W, H, AxisA, (fractal_params.a.min + fractal_params.a.max) / 2,
			(fractal_params.a.max - fractal_params.a.min) / 2, ra.first, ra.second, step, decimals, LabelLeft, options.fg, options);
	}
	else
	{
		draw_grid_value_lines(img, W, H, fb, rb.first, rb.second, step, decimals, LabelBottom, fg_b, options);
		draw_grid_value_lines(img, W, H, fa, ra.first, ra.second, step, decimals, LabelLeft, options.fg, options);
	}
}
