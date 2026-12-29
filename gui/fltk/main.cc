#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <fstream>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#include <FL/Fl.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Check_Button.H>
#include <FL/Fl_Choice.H>
#include <FL/Fl_Float_Input.H>
#include <FL/Fl_Native_File_Chooser.H>
#include <FL/Fl_Group.H>
#include <FL/Fl_Input.H>
#include <FL/Fl_Int_Input.H>
#include <FL/Fl_Multiline_Input.H>
#include <FL/Fl_Progress.H>
#include <FL/Fl_Round_Button.H>
#include <FL/Fl_RGB_Image.H>
#include <FL/Fl_Scroll.H>
#include <FL/Fl_Window.H>
#include <FL/fl_ask.H>

#include <omp.h>

#include "fractal_type.hh"
#include "grid.hh"
#include "render.hh"
#include "rgb.hh"

namespace
{

class PreviewWindow;

class PreviewScroll : public Fl_Scroll
{
public:
	PreviewScroll(const int x, const int y, const int w, const int h, PreviewWindow* owner)
	: Fl_Scroll(x, y, w, h)
	, owner_(owner)
	{}

	void resize(int x, int y, int w, int h) override;

private:
	PreviewWindow* owner_;
};

class PreviewBox : public Fl_Box
{
public:
	PreviewBox(const int x, const int y, const int w, const int h, PreviewWindow* owner)
	: Fl_Box(x, y, w, h)
	, owner_(owner)
	{}

	void draw() override;
	int handle(int event) override;
	void set_image(Fl_RGB_Image* image)
	{
		image_ = image;
		drag_x_ = 0;
		drag_y_ = 0;
		redraw();
	}
	void set_drag_offset(const int x, const int y)
	{
		drag_x_ = x;
		drag_y_ = y;
		redraw();
	}

private:
	PreviewWindow* owner_;
	Fl_RGB_Image* image_ = nullptr;
	int drag_x_ = 0;
	int drag_y_ = 0;
};

int parse_positive(const char* text, const char* label, const int minimum, const int maximum)
{
	char* end = nullptr;
	const long value = std::strtol(text, &end, 10);
	if (text[0] == '\0' || *end != '\0' || value < minimum || value > maximum)
		throw std::invalid_argument(std::string(label) + " must be between " +
			std::to_string(minimum) + " and " + std::to_string(maximum) + ".");
	return int(value);
}

bool try_parse_coordinate(const char* text, double& value)
{
	char* end = nullptr;
	const double parsed = std::strtod(text, &end);
	if (text[0] == '\0' || *end != '\0' || !std::isfinite(parsed))
		return false;
	value = parsed;
	return true;
}

double parse_coordinate(const char* text, const char* label)
{
	double value;
	if (!try_parse_coordinate(text, value))
		throw std::invalid_argument(std::string(label) + " must be a finite number.");
	return value;
}

std::string format_coordinate(const double value)
{
	char text[32];
	snprintf(text, sizeof(text), "%.9g", value);
	return text;
}

std::string format_command_value(const double value)
{
	char text[32];
	snprintf(text, sizeof(text), "%.17g", value);
	return text;
}

class PreviewWindow
{
public:
	PreviewWindow()
	: window_(900, 680, "Lyapunov preview")
	, width_(100, 40, 100, 28, "Width")
	, height_(100, 78, 100, 28, "Height")
	, iterations_(100, 116, 100, 28, "Iterations")
	, sequence_(100, 154, 120, 28, "Sequence")
	, type_(100, 192, 120, 28, "Type")
	, x_min_(55, 252, 70, 26)
	, x_max_(135, 252, 70, 26)
	, y_min_(55, 280, 70, 26)
	, y_max_(135, 280, 70, 26)
	, z_min_(55, 308, 70, 26)
	, z_max_(135, 308, 70, 26)
	, d_value_(55, 336, 150, 26)
	, e_value_(55, 364, 150, 26)
	, sync_size_(20, 398, 200, 28, "Sync preview size")
	, grid_(20, 428, 200, 28, "Coordinate grid")
	, render_button_(20, 466, 200, 32, "Render")
	, command_button_(20, 506, 200, 32, "Command line")
	, save_button_(20, 544, 200, 32, "Save image")
	, progress_(20, 582, 200, 30, "Ready")
	, preview_scroll_(nullptr)
	, preview_(nullptr)
	, zoom_in_(240, 590, 190, 30, "Zoom in 200%")
	, center_point_(430, 590, 190, 30, "Center here")
	, zoom_out_(620, 590, 190, 30, "Zoom out 50%")
	{
		window_.begin();
		width_.value("256");
		height_.value("256");
		iterations_.value("400");
		sequence_.value("BBBABBAAAAAA");
		x_min_.value("2.4");
		x_max_.value("3.999");
		y_min_.value("2.4");
		y_max_.value("3.999");
		z_min_.value("2.5");
		z_max_.value("4");
		d_value_.value("3.7");
		e_value_.value("3");
		x_axis_.label("X");
		y_axis_.label("Y");
		z_axis_.label("Z");
		d_axis_.label("D");
		e_axis_.label("E");
		min_heading_.label("min");
		max_heading_.label("max");
		type_.add("plain");
		type_.add("circle");
		type_.add("sphere");
		type_.add("tileable");
		type_.add("tileable-loop");
		type_.add("zoom");
		type_.value(0);
		zoom_in_.type(FL_RADIO_BUTTON);
		center_point_.type(FL_RADIO_BUTTON);
		zoom_out_.type(FL_RADIO_BUTTON);
		zoom_in_.value(1);
		render_button_.callback(render_callback, this);
		command_button_.callback(command_callback, this);
		save_button_.callback(save_callback, this);
		sync_size_.callback(sync_size_callback, this);
		progress_.minimum(0);
		progress_.maximum(1);
		progress_.value(0);
		previous_render_progress_ = render_progress;
		progress_target_.store(this);
		render_progress = render_progress_callback;
		preview_scroll_ = new PreviewScroll(240, 20, 640, 560, this);
		preview_scroll_->box(FL_DOWN_BOX);
		preview_scroll_->begin();
		preview_ = new PreviewBox(240 + Fl::box_dx(preview_scroll_->box()),
			20 + Fl::box_dy(preview_scroll_->box()), 1, 1, this);
		preview_->box(FL_NO_BOX);
		preview_->align(FL_ALIGN_INSIDE | FL_ALIGN_CENTER);
		preview_scroll_->end();
		window_.resizable(preview_scroll_);
		window_.end();
		ui_ready_ = true;
	}

	~PreviewWindow()
	{
		if (worker_.joinable())
			worker_.join();
		if (progress_target_.load() == this)
		{
			render_progress = previous_render_progress_;
			progress_target_.store(nullptr);
		}
	}

	void show()
	{
		window_.show();
	}

private:
	friend class PreviewBox;
	friend class PreviewScroll;

	static void render_callback(Fl_Widget*, void* data)
	{
		static_cast<PreviewWindow*>(data)->start_render();
	}

	static void command_callback(Fl_Widget*, void* data)
	{
		static_cast<PreviewWindow*>(data)->show_command_line();
	}

	static void save_callback(Fl_Widget*, void* data)
	{
		static_cast<PreviewWindow*>(data)->save_image();
	}

	static void finish_callback(void* data)
	{
		static_cast<PreviewWindow*>(data)->finish_render();
	}

	static void progress_update_callback(void* data)
	{
		static_cast<PreviewWindow*>(data)->update_progress_bar();
	}

	static void render_progress_callback(const int current, const int total)
	{
		if (auto* target = progress_target_.load())
			target->queue_progress_update(current, total);
	}

	static void sync_size_callback(Fl_Widget*, void* data)
	{
		auto& self = *static_cast<PreviewWindow*>(data);
		if (self.sync_size_.value())
			self.update_size_inputs();
	}

	void preview_resized()
	{
		if (ui_ready_ && sync_size_.value())
			update_size_inputs();
	}

	void update_size_inputs()
	{
		const int width = std::clamp(preview_scroll_->w() - Fl::box_dw(preview_scroll_->box()), 16, 4096);
		const int height = std::clamp(preview_scroll_->h() - Fl::box_dh(preview_scroll_->box()), 16, 4096);
		width_.value(std::to_string(width).c_str());
		height_.value(std::to_string(height).c_str());
		adjust_x_range_for_aspect(width, height);
	}

	void adjust_x_range_for_aspect(const int width, const int height)
	{
		double x_min, x_max, y_min, y_max;
		if (!try_parse_coordinate(x_min_.value(), x_min) ||
			!try_parse_coordinate(x_max_.value(), x_max) ||
			!try_parse_coordinate(y_min_.value(), y_min) ||
			!try_parse_coordinate(y_max_.value(), y_max) ||
			x_min >= x_max || y_min >= y_max || width <= 0 || height <= 0)
			return;

		const double center_x = (x_min + x_max) / 2.0;
		const double half_width = (y_max - y_min) * width / (2.0 * height);
		x_min_.value(format_coordinate(center_x - half_width).c_str());
		x_max_.value(format_coordinate(center_x + half_width).c_str());
	}

	void update_preview_image()
	{
		if (!source_image_)
			return;

		preview_->resize(preview_scroll_->x() + Fl::box_dx(preview_scroll_->box()),
			preview_scroll_->y() + Fl::box_dy(preview_scroll_->box()),
			source_image_->w(), source_image_->h());
		preview_->set_image(source_image_.get());
		preview_scroll_->init_sizes();
		preview_scroll_->scroll_to(0, 0);
		preview_scroll_->redraw();
	}

	void preview_pointer_down(const int x, const int y)
	{
		if (!render_button_.active() || !source_image_)
		{
			pointer_down_ = false;
			return;
		}

		pointer_down_ = true;
		pointer_moved_ = false;
		drag_start_x_ = x;
		drag_start_y_ = y;
	}

	void preview_pointer_drag(const int x, const int y)
	{
		if (!pointer_down_)
			return;

		const int dx = x - drag_start_x_;
		const int dy = y - drag_start_y_;
		if (std::max(std::abs(dx), std::abs(dy)) >= DragThreshold)
		{
			pointer_moved_ = true;
			preview_->set_drag_offset(dx, dy);
		}
	}

	void preview_pointer_up(const int x, const int y)
	{
		if (!pointer_down_)
			return;

		pointer_down_ = false;
		const int dx = x - drag_start_x_;
		const int dy = y - drag_start_y_;
		pointer_moved_ = pointer_moved_ ||
			std::max(std::abs(dx), std::abs(dy)) >= DragThreshold;
		if (!pointer_moved_)
		{
			preview_clicked(x, y);
			return;
		}

		preview_->set_drag_offset(dx, dy);
		try
		{
			const double x_min = parse_coordinate(x_min_.value(), "X minimum");
			const double x_max = parse_coordinate(x_max_.value(), "X maximum");
			const double y_min = parse_coordinate(y_min_.value(), "Y minimum");
			const double y_max = parse_coordinate(y_max_.value(), "Y maximum");
			if (x_min >= x_max || y_min >= y_max)
				throw std::invalid_argument("Each coordinate minimum must be less than its maximum.");

			const double x_shift = (preview_scroll_->xposition() - dx) * (x_max - x_min) /
				source_image_->w();
			const double y_shift = (dy - preview_scroll_->yposition()) * (y_max - y_min) /
				source_image_->h();
			x_min_.value(format_coordinate(x_min + x_shift).c_str());
			x_max_.value(format_coordinate(x_max + x_shift).c_str());
			y_min_.value(format_coordinate(y_min + y_shift).c_str());
			y_max_.value(format_coordinate(y_max + y_shift).c_str());
			start_render();
		}
		catch (const std::exception& e)
		{
			preview_->set_drag_offset(0, 0);
			fl_alert("%s", e.what());
		}
	}

	void preview_clicked(const int x, const int y)
	{
		if (!render_button_.active() || !source_image_ || x < 0 || x >= source_image_->w() ||
			y < 0 || y >= source_image_->h())
			return;

		try
		{
			const double x_min = parse_coordinate(x_min_.value(), "X minimum");
			const double x_max = parse_coordinate(x_max_.value(), "X maximum");
			const double y_min = parse_coordinate(y_min_.value(), "Y minimum");
			const double y_max = parse_coordinate(y_max_.value(), "Y maximum");
			const double u = double(x) / source_image_->w();
			const double v = double(y) / source_image_->h();
			const double center_x = x_min + u * (x_max - x_min);
			const double center_y = y_max - v * (y_max - y_min);
			double zoom = 1.0;
			if (zoom_in_.value())
				zoom = 2.0;
			else if (zoom_out_.value())
				zoom = 0.5;

			const double half_width = (x_max - x_min) / (2.0 * zoom);
			const double half_height = (y_max - y_min) / (2.0 * zoom);
			x_min_.value(format_coordinate(center_x - half_width).c_str());
			x_max_.value(format_coordinate(center_x + half_width).c_str());
			y_min_.value(format_coordinate(center_y - half_height).c_str());
			y_max_.value(format_coordinate(center_y + half_height).c_str());
			start_render();
		}
		catch (const std::exception& e)
		{
			preview_->set_drag_offset(0, 0);
			fl_alert("%s", e.what());
		}
	}

	void queue_progress_update(const int current, const int total)
	{
		if (!rendering_.load())
			return;
		progress_total_.store(total);
		int latest = progress_current_.load();
		while (latest < current)
		{
			if (progress_current_.compare_exchange_weak(latest, current))
			{
				latest = current;
				break;
			}
		}
		const int interval = progress_update_interval_.load();
		if (latest == total || latest % interval == 0)
			Fl::awake(progress_update_callback, this);
	}

	void update_progress_bar()
	{
		if (!rendering_.load())
			return;
		const int current = progress_current_.load();
		const int total = progress_total_.load();
		progress_.maximum(float(std::max(1, total)));
		progress_.value(float(current));
		progress_.copy_label(("Lines: " + std::to_string(current) + " / " +
			std::to_string(total)).c_str());
	}

	static std::string shell_quote(const std::string& value)
	{
		std::string quoted = "'";
		for (const char ch : value)
		{
			if (ch == '\'')
				quoted += "'\\''";
			else
				quoted += ch;
		}
		quoted += "'";
		return quoted;
	}

	std::string command_line() const
	{
		const int width = parse_positive(width_.value(), "Width", 16, 4096);
		const int height = parse_positive(height_.value(), "Height", 16, 4096);
		const int iterations = parse_positive(iterations_.value(), "Iterations", 1, 100000);
		const std::string sequence = sequence_.value();
		if (sequence.empty() || !std::all_of(sequence.begin(), sequence.end(), [](const char ch) {
			return ch >= 'A' && ch <= 'E';
		}))
			throw std::invalid_argument("Sequence must contain only letters A through E.");

		const double x_min = parse_coordinate(x_min_.value(), "X minimum");
		const double x_max = parse_coordinate(x_max_.value(), "X maximum");
		const double y_min = parse_coordinate(y_min_.value(), "Y minimum");
		const double y_max = parse_coordinate(y_max_.value(), "Y maximum");
		const double z_min = parse_coordinate(z_min_.value(), "Z minimum");
		const double z_max = parse_coordinate(z_max_.value(), "Z maximum");
		const double d = parse_coordinate(d_value_.value(), "D");
		const double e = parse_coordinate(e_value_.value(), "E");
		if (x_min >= x_max || y_min >= y_max || z_min >= z_max)
			throw std::invalid_argument("Each coordinate minimum must be less than its maximum.");

		const std::string type = type_.text() ? type_.text() : "plain";
		std::vector<std::string> arguments = {
			"lyapunov", "-W", std::to_string(width), "-H", std::to_string(height),
			"-i", std::to_string(iterations), "-s", sequence, "-t", type,
			"-x", format_command_value(x_min), "-X", format_command_value(x_max),
			"-y", format_command_value(y_max), "-Y", format_command_value(y_min),
			"-z", format_command_value(z_min), "-Z", format_command_value(z_max),
			"-D", format_command_value(d), "-E", format_command_value(e)
		};
		if (grid_.value())
			arguments.emplace_back("--grid");

		std::string command;
		for (const auto& argument : arguments)
		{
			if (!command.empty())
				command += ' ';
			command += shell_quote(argument);
		}
		return command + " > 'lyapunov.ppm'";
	}

	void show_command_line()
	{
		try
		{
			const std::string command = command_line();
			Fl_Window dialog(620, 150, "Command line");
			dialog.begin();
			Fl_Multiline_Input input(10, 10, 600, 90, "Command");
			Fl_Button close(510, 110, 100, 30, "Close");
			input.value(command.c_str());
			input.readonly(1);
			close.callback([](Fl_Widget*, void* data) {
				static_cast<Fl_Window*>(data)->hide();
			}, &dialog);
			dialog.end();
			dialog.set_modal();
			dialog.show();
			while (dialog.shown())
				Fl::wait();
		}
		catch (const std::exception& e)
		{
			fl_alert("%s", e.what());
		}
	}

	void save_image()
	{
		if (!source_image_)
		{
			fl_alert("Render an image before saving.");
			return;
		}

		Fl_Native_File_Chooser chooser(Fl_Native_File_Chooser::BROWSE_SAVE_FILE);
		chooser.title("Save rendered image");
		chooser.filter("PPM image\t*.ppm");
		chooser.options(Fl_Native_File_Chooser::SAVEAS_CONFIRM | Fl_Native_File_Chooser::USE_FILTER_EXT);
		chooser.preset_file("lyapunov.ppm");
		const int result = chooser.show();
		if (result != 0)
		{
			if (result < 0)
				fl_alert("Could not open the save dialog: %s", chooser.errmsg());
			return;
		}

		const char* filename = chooser.filename();
		if (!filename || !*filename)
		{
			fl_alert("The save dialog did not return a file name.");
			return;
		}

		std::ofstream output(filename, std::ios::binary);
		if (!output)
		{
			fl_alert("Could not open \"%s\" for writing.", filename);
			return;
		}
		output << "P6\n" << source_image_->w() << ' ' << source_image_->h() << "\n255\n";
		output.write(reinterpret_cast<const char*>(image_bytes_.data()),
			static_cast<std::streamsize>(image_bytes_.size()));
		output.close();
		if (!output)
		{
			fl_alert("Could not write the PPM image to \"%s\".", filename);
			return;
		}
		progress_.copy_label("Image saved");
	}

	void start_render()
	{
		try
		{
			const int width = parse_positive(width_.value(), "Width", 16, 4096);
			const int height = parse_positive(height_.value(), "Height", 16, 4096);
			const int iterations = parse_positive(iterations_.value(), "Iterations", 1, 100000);
			const std::string sequence = sequence_.value();
			if (sequence.empty() || !std::all_of(sequence.begin(), sequence.end(), [](const char ch) {
				return ch >= 'A' && ch <= 'E';
			}))
				throw std::invalid_argument("Sequence must contain only letters A through E.");

			const double x_min = parse_coordinate(x_min_.value(), "X minimum");
			const double x_max = parse_coordinate(x_max_.value(), "X maximum");
			const double y_min = parse_coordinate(y_min_.value(), "Y minimum");
			const double y_max = parse_coordinate(y_max_.value(), "Y maximum");
			const double z_min = parse_coordinate(z_min_.value(), "Z minimum");
			const double z_max = parse_coordinate(z_max_.value(), "Z maximum");
			const double d = parse_coordinate(d_value_.value(), "D");
			const double e = parse_coordinate(e_value_.value(), "E");
			if (x_min >= x_max || y_min >= y_max || z_min >= z_max)
				throw std::invalid_argument("Each coordinate minimum must be less than its maximum.");

			const std::string type = type_.text() ? type_.text() : "plain";
			const bool draw_coordinate_grid = grid_.value() != 0;
			render_button_.deactivate();
			rendering_.store(true);
			progress_current_.store(0);
			progress_total_.store(height);
			progress_update_interval_.store(std::max(1, height / 100));
			progress_.maximum(float(height));
			progress_.value(0);
			progress_.copy_label(("Lines: 0 / " + std::to_string(height)).c_str());
			preview_->redraw();

			worker_ = std::thread([this, width, height, iterations, sequence, type, draw_coordinate_grid,
				x_min, x_max, y_min, y_max, z_min, z_max, d, e] {
				std::vector<RGB> pixels;
				std::string error;
				try
				{
					omp_set_num_threads(32);
					FractalParams params;
					params.a.size = unsigned(height);
					params.a.min = y_max;
					params.a.max = y_min;
					params.b.size = unsigned(width);
					params.b.min = x_min;
					params.b.max = x_max;
					params.c.min = z_min;
					params.c.max = z_max;
					params.d = d;
					params.e = e;
					params.max_iter = iterations;
					params.sequence = sequence;
					auto fractal_type = make_fractal_type(type, params.a, params.b, params.c,
						params.d, params.e, {});
					pixels.resize(size_t(width) * size_t(height));
					render_lyapunov(pixels, params, *fractal_type, 0);
					if (draw_coordinate_grid)
						draw_grid(pixels, params, *fractal_type, false, GridOptions::parse(""));
				}
				catch (const std::exception& e)
				{
					error = e.what();
				}
				catch (...)
				{
					error = "Rendering failed with an unknown error.";
				}
				{
					std::lock_guard<std::mutex> lock(result_mutex_);
					completed_pixels_ = std::move(pixels);
					completed_width_ = width;
					completed_height_ = height;
					completed_error_ = std::move(error);
				}
				Fl::awake(finish_callback, this);
			});
		}
		catch (const std::exception& e)
		{
			rendering_.store(false);
			render_button_.activate();
			progress_.copy_label("Render failed");
			preview_->set_drag_offset(0, 0);
			fl_alert("%s", e.what());
		}
	}

	void finish_render()
	{
		if (worker_.joinable())
			worker_.join();
		rendering_.store(false);

		std::vector<RGB> pixels;
		int width, height;
		std::string error;
		{
			std::lock_guard<std::mutex> lock(result_mutex_);
			pixels = std::move(completed_pixels_);
			width = completed_width_;
			height = completed_height_;
			error = std::move(completed_error_);
		}

		render_button_.activate();
		if (!error.empty())
		{
			progress_.copy_label("Render failed");
			preview_->set_drag_offset(0, 0);
			fl_alert("%s", error.c_str());
			return;
		}

		preview_->set_image(nullptr);
		source_image_.reset();
		image_bytes_.resize(pixels.size() * 3);
		for (size_t i = 0; i < pixels.size(); ++i)
		{
			image_bytes_[i * 3] = pixels[i].r;
			image_bytes_[i * 3 + 1] = pixels[i].g;
			image_bytes_[i * 3 + 2] = pixels[i].b;
		}
		source_image_.reset(new Fl_RGB_Image(image_bytes_.data(), width, height, 3));
		update_preview_image();
		progress_.value(float(height));
		progress_.copy_label("Render complete");
		preview_->redraw();
	}

	Fl_Window window_;
	Fl_Int_Input width_;
	Fl_Int_Input height_;
	Fl_Int_Input iterations_;
	Fl_Input sequence_;
	Fl_Choice type_;
	Fl_Box min_heading_{55, 224, 70, 26};
	Fl_Box max_heading_{135, 224, 70, 26};
	Fl_Box x_axis_{20, 252, 30, 26};
	Fl_Box y_axis_{20, 280, 30, 26};
	Fl_Box z_axis_{20, 308, 30, 26};
	Fl_Box d_axis_{20, 336, 30, 26};
	Fl_Box e_axis_{20, 364, 30, 26};
	Fl_Float_Input x_min_;
	Fl_Float_Input x_max_;
	Fl_Float_Input y_min_;
	Fl_Float_Input y_max_;
	Fl_Float_Input z_min_;
	Fl_Float_Input z_max_;
	Fl_Float_Input d_value_;
	Fl_Float_Input e_value_;
	Fl_Check_Button sync_size_;
	Fl_Check_Button grid_;
	Fl_Button render_button_;
	Fl_Button command_button_;
	Fl_Button save_button_;
	Fl_Progress progress_;
	PreviewScroll* preview_scroll_;
	PreviewBox* preview_;
	Fl_Round_Button zoom_in_;
	Fl_Round_Button center_point_;
	Fl_Round_Button zoom_out_;
	bool ui_ready_ = false;
	std::thread worker_;
	std::mutex result_mutex_;
	std::vector<RGB> completed_pixels_;
	int completed_width_ = 0;
	int completed_height_ = 0;
	std::string completed_error_;
	std::vector<unsigned char> image_bytes_;
	std::unique_ptr<Fl_RGB_Image> source_image_;
	std::atomic<int> progress_current_{0};
	std::atomic<int> progress_total_{0};
	std::atomic<int> progress_update_interval_{1};
	std::atomic<bool> rendering_{false};
	void (*previous_render_progress_)(int, int) = nullptr;
	bool pointer_down_ = false;
	bool pointer_moved_ = false;
	int drag_start_x_ = 0;
	int drag_start_y_ = 0;
	static constexpr int DragThreshold = 3;
	static std::atomic<PreviewWindow*> progress_target_;
};

std::atomic<PreviewWindow*> PreviewWindow::progress_target_{nullptr};

void PreviewScroll::resize(const int x, const int y, const int w, const int h)
{
	Fl_Scroll::resize(x, y, w, h);
	owner_->preview_resized();
}

int PreviewBox::handle(const int event)
{
	if (event == FL_PUSH && Fl::event_button() == FL_LEFT_MOUSE)
	{
		owner_->preview_pointer_down(Fl::event_x() - x(), Fl::event_y() - y());
		return 1;
	}
	if (event == FL_DRAG)
	{
		owner_->preview_pointer_drag(Fl::event_x() - x(), Fl::event_y() - y());
		return 1;
	}
	if (event == FL_RELEASE)
	{
		owner_->preview_pointer_up(Fl::event_x() - x(), Fl::event_y() - y());
		return 1;
	}
	return Fl_Box::handle(event);
}

void PreviewBox::draw()
{
	if (image_)
		image_->draw(x() + drag_x_, y() + drag_y_);
}

} // namespace

int main()
{
	Fl::lock();
	PreviewWindow app;
	app.show();
	return Fl::run();
}
