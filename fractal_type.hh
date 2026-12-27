
#ifndef FRACTAL_TYPE_HH
#define FRACTAL_TYPE_HH

#include <array>
#include <memory>
#include <ostream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#include "fractal_params.hh"

struct SinCos { double s, c; };


class FractalType
{
public:
	FractalType(const Dimension& _a, const Dimension& _b)
	: a(_a), b(_b)
	{}

	virtual ~FractalType() = default;

	virtual void per_image(double values[5], unsigned frame) const = 0;
	virtual void per_line (double values[5], unsigned frame, unsigned line) const = 0;
	virtual void per_pixel(double values[5], unsigned frame, unsigned line, unsigned column) const = 0;
	[[nodiscard]] virtual const char* name() const = 0;

protected:
	const Dimension& a;
	const Dimension& b;
};


class SimpleFractalType : public FractalType
{
public:
	SimpleFractalType(const Dimension& _a, const Dimension& _b, const Dimension& _c, double _d, double _e)
	: FractalType(_a, _b), c(_c), d(_d), e(_e)
	{}

	void per_image(double values[5], unsigned frame) const override
	{
		values[2] = (c.size > 0) ? c.min + (c.max-c.min)/c.size*(frame+0.5) : c.min;
		values[3] = d;
		values[4] = e;
	}

	void per_line (double values[5], unsigned /*frame*/, unsigned line) const override
	{
		values[0] = a.min + (a.max-a.min)/a.size*(line+0.5);
	}

	void per_pixel(double values[5], unsigned /*frame*/, unsigned /*line*/, unsigned column) const override
	{
		values[1] = b.min + (b.max-b.min)/b.size*(column+0.5);
	}

	[[nodiscard]] const char* name() const override { return "plain"; }

protected:
	const Dimension c;
	const double d;
	const double e;
};


struct Vec3 { double x, y, z; };
// unit quaternion, shared by the Catmull-Rom spline path implementations
struct Quat { double w, x, y, z; };

// position and orientation of the image window in the unit ABC cube for one
// frame: a pixel with window coordinates u, v in [0,1] maps to
// corner + u_axis*u + v_axis*v
struct WindowPose
{
	Vec3 corner;
	Vec3 u_axis;
	Vec3 v_axis;
};

// a time-dependent path of the image window through the unit ABC cube
class FlightPath
{
public:
	virtual ~FlightPath() = default;

	// window pose for the given frame out of frameCount total frames
	// (frameCount <= 1: single frame, use the start pose)
	[[nodiscard]] virtual WindowPose poseAt(unsigned frame, unsigned frameCount) const = 0;
	[[nodiscard]] virtual const char* name() const = 0;

	// optional auxiliary path data (path curve, keyframes, hinge edges) for
	// the tour visualization (scripts/cube_tour.py), written to the stream as
	// tagged lines; frameCount = number of animation frames
	virtual void dumpPathData(std::ostream&, unsigned) const {}
};


class FixedPosePath final : public FlightPath
{
public:
	explicit FixedPosePath(const WindowPose& pose)
	: pose(pose)
	{}

	WindowPose poseAt(unsigned, unsigned) const override { return pose; }

	[[nodiscard]] const char* name() const override { return "threeplane"; }

private:
	const WindowPose pose;
};


// a distortion applied to the normalized image window coordinates before the
// flight mapping: u = (column+0.5)/b.size (horizontal), v = (line+0.5)/a.size
// (vertical), both in [0,1]. Any warp can be combined with any flight path.
// With _animated (CLI: -A), the main effect ramps up linearly over the
// animation: factor (frame+1)/frameCount at frame 0 -> 1 (frameCount-1).
// The supported warps scale their amount (amplitude/angle/lens) by that
// factor; zoom is already animated over the frames, inversion has no
// sensible ramp (unsupported).
class Warp
{
public:
	virtual ~Warp() = default;

	virtual void warp(double& u, double& v, unsigned frame, unsigned frameCount, unsigned line, unsigned column, unsigned a_size, unsigned b_size) const = 0;
	[[nodiscard]] virtual const char* name() const = 0;

	void set_animated(bool animated) { _animated = animated; }
	[[nodiscard]] bool animated() const { return _animated; }

protected:
	// the per-frame ramp factor for animated warps (1.0 when not animated)
	[[nodiscard]] double anim_factor(unsigned frame, unsigned frameCount) const
	{
		return _animated ? double(frame + 1) / double(frameCount) : 1.0;
	}

private:
	bool _animated = false;
};

namespace detail
{
// 2D Perlin gradient noise, value roughly in [-1, 1]
struct Perlin
{
	explicit Perlin(unsigned seed);
	[[nodiscard]] double noise(double x, double y) const;

private:
	int perm[512] = {};
};
}

// sinusoidal warp of the window (same shape and parameters as the "wavy"
// fractal type, applied in window coordinates): the A direction (v) wobbles
// along the columns, the B direction (u) along the lines
// _params: <freq_a>,<amp_a>,<phase_a_deg>[,<freq_b>,<amp_b>,<phase_b_deg>]
// (frequency = waves per axis, amplitude = fraction of the window size,
// phase in degrees; the B triple defaults to the A values; default 1,0.02,0)
class WavyWarp : public Warp
{
public:
	explicit WavyWarp(const std::vector<double>& params)
	: freq_a(params.size()>0 ? params[0] : 1.0)
	, amp_a(params.size()>1 ? params[1] : 0.02)
	, phase_a(2.0*M_PI * (params.size()>2 ? params[2] : 0.0) / 360.0)
	, freq_b(params.size()>3 ? params[3] : freq_a)
	, amp_b(params.size()>4 ? params[4] : amp_a)
	, phase_b(params.size()>5 ? 2.0*M_PI*params[5]/360.0 : phase_a)
	{}

	void warp(double& u, double& v, unsigned, unsigned, unsigned line, unsigned column, unsigned a_size, unsigned b_size) const override;
	[[nodiscard]] const char* name() const override { return "wavy"; }

private:
	const double freq_a, amp_a, phase_a;
	const double freq_b, amp_b, phase_b;
};

// Perlin-noise warp of the window (same shape and parameters as the "noise"
// fractal type, applied in window coordinates)
// _params: <frequency>,<amp_a>,<amp_b>[,<seed>] (frequency = noise cells per
// window axis, amplitude = fraction of the window size; default 3,0.333,0.333,0)
class NoiseWarp : public Warp
{
public:
	explicit NoiseWarp(const std::vector<double>& params)
	: freq(params.size()>0 ? params[0] : 3.0)
	, amp_a(params.size()>1 ? params[1] : 0.333)
	, amp_b(params.size()>2 ? params[2] : 0.333)
	, perlin(params.size()>3 ? unsigned(params[3]) : 0)
	{}

	void warp(double& u, double& v, unsigned, unsigned, unsigned line, unsigned column, unsigned a_size, unsigned b_size) const override;
	[[nodiscard]] const char* name() const override { return "noise"; }

private:
	const double freq, amp_a, amp_b;
	const detail::Perlin perlin;
};

// reflection of the window about a fixed circle in the window plane
// (same shape as the "inversion" fractal type, applied in window coordinates)
// _params: [center_a,center_b[,radius]] as fractions of the window size
// (default: window center 0.5,0.5, radius half of the window height 0.5)
class InversionWarp : public Warp
{
public:
	explicit InversionWarp(const std::vector<double>& params)
	: center_v(params.size()>0 ? params[0] : 0.5)
	, center_u(params.size()>1 ? params[1] : 0.5)
	, radius(params.size()>2 ? params[2] : 0.5)
	{}

	void warp(double& u, double& v, unsigned, unsigned, unsigned, unsigned, unsigned, unsigned) const override;
	[[nodiscard]] const char* name() const override { return "inversion"; }

private:
	const double center_v, center_u, radius;
};

// twist: rotates every window point about the window center by an angle
// proportional to the square of its distance from the center: the center
// stays fixed, the border winds up (twirl)
// _params: <twist_degrees>[,radius] (default 180, 0.7071: the full twist is
// reached at the given distance, default: the window corner)
class TwistWarp : public Warp
{
public:
	explicit TwistWarp(const std::vector<double>& params)
	: twist(2.0*M_PI * (params.size()>0 ? params[0] : 180.0) / 360.0)
	, radius(params.size()>1 ? params[1] : 0.7071)
	{}

	void warp(double& u, double& v, unsigned, unsigned, unsigned, unsigned, unsigned, unsigned) const override;
	[[nodiscard]] const char* name() const override { return "twist"; }

private:
	const double twist;  // full twist angle in radians (at r = radius)
	const double radius; // distance (in window units) where the full twist is reached
};

// swirl: a vortex about the window center: the twist angle grows
// exponentially with the distance from the center (the center is almost
// undisturbed, the border is strongly wound up)
// _params: <twist_degrees>[,radius][,decay] (default 180, 0.7071, 3):
// theta(r) = twist * exp(-decay * (1 - min(r, radius)/radius))
class SwirlWarp : public Warp
{
public:
	explicit SwirlWarp(const std::vector<double>& params)
	: twist(2.0*M_PI * (params.size()>0 ? params[0] : 180.0) / 360.0)
	, radius(params.size()>1 ? params[1] : 0.7071)
	, decay(params.size()>2 ? params[2] : 3.0)
	{}

	void warp(double& u, double& v, unsigned, unsigned, unsigned, unsigned, unsigned, unsigned) const override;
	[[nodiscard]] const char* name() const override { return "swirl"; }

private:
	const double twist;  // twist angle in radians (at r = radius)
	const double radius; // distance (in window units) where the full twist is reached
	const double decay;  // exponential falloff toward the center
};

// mobius: a Moebius transform of the window (Poincare-disk automorphism,
// "hyperbolic lens"): the content is pulled toward (tx,ty) while the opposite
// side is compressed conformally; unlike inversion the inside stays inside
// _params: [tx,ty][,radius] (default 0.15,0,0.5), in fractions of the window
// size; |t| must stay inside the unit circle in the normalized plane
// (throw otherwise)
class MobiusWarp : public Warp
{
public:
	explicit MobiusWarp(const std::vector<double>& params)
	: tx(params.size()>0 ? params[0] : 0.15)
	, ty(params.size()>1 ? params[1] : 0.0)
	, radius(params.size()>2 ? params[2] : 0.5)
	{
		const double a = tx / radius, b = ty / radius;
		if (a*a + b*b >= 1.0)
			throw std::invalid_argument("mobius: the lens center (tx,ty) must be inside the unit circle in the normalized plane (got "
				+ std::to_string(std::sqrt(a*a + b*b)) + ")");
	}

	void warp(double& u, double& v, unsigned, unsigned, unsigned, unsigned, unsigned, unsigned) const override;
	[[nodiscard]] const char* name() const override { return "mobius"; }

private:
	const double tx, ty, radius;
};

// zoom warp of the window about its center over the animation (same shape and
// parameters as the "zoom" fractal type, applied in window coordinates)
// _params: <total_zoom_factor>,<total_rotation_degrees> (default 0.1,360)
class ZoomWarp : public Warp
{
public:
	explicit ZoomWarp(const std::vector<double>& params)
	: zoom_total(params.size()>0 ? params[0] : 0.1)
	, rot_total(params.size()>1 ? params[1] * M_PI/180.0 : 2*M_PI)
	, cache_frame(~0u)
	{}

	void warp(double& u, double& v, unsigned frame, unsigned frameCount, unsigned, unsigned, unsigned, unsigned) const override;
	[[nodiscard]] const char* name() const override { return "zoom"; }

private:
	const double zoom_total, rot_total;
	// per-frame coefficients s*sin(theta), s*cos(theta), cached by warp()
	mutable unsigned cache_frame;
	mutable double s_sin = 1.0, s_cos = 1.0;
};

// generic flight: a FlightPath provides the image window pose in the unit
// ABC cube per frame, each pixel is the affine combination
// corner + u_axis*u + v_axis*v scaled to the a/b/c ranges
class Flight : public SimpleFractalType
{
public:
	Flight(const Dimension& _a, const Dimension& _b, const Dimension& _c, double _d, double _e, std::unique_ptr<FlightPath>&& _path, std::unique_ptr<Warp>&& _warp = nullptr)
	: SimpleFractalType(_a, _b, _c, _d, _e)
	, path(std::move(_path))
	, warp(std::move(_warp))
	{}

	void per_image(double values[5], unsigned frame) const override;
	void per_line (double values[5], unsigned frame, unsigned line) const override;
	void per_pixel(double values[5], unsigned frame, unsigned line, unsigned column) const override;

	// (a, b) at normalized window coordinates u, v (without warp); uses the
	// per-frame pose cached by per_image
	void window_ab(double u, double v, double& a, double& b) const;
	// c at normalized window coordinates u, v (without warp)
	double window_c(double u, double v) const;

	[[nodiscard]] const char* name() const override { return path->name(); }

private:
	std::unique_ptr<FlightPath> path;
	std::unique_ptr<Warp> warp; // optional distortion of the window (nullptr: none)

	// Cached by per_image(). The renderer must call per_image()
	// once per frame before entering the parallel pixel loop.
	// Frames must not be processed concurrently on the same instance.
	mutable WindowPose pose{};
	mutable unsigned pose_frame{~0u};
};

// the classic sixsides flight: the (A,B) slice at C=cmin tilts about 6 cube
// edges (90 degrees each, axes A,C,B,A,C,B), visiting all 6 faces of the
// ABC cube and ending back at the start face (window rotated 180 degrees)
// _params: [rotate][,ease]
//   rotate: 1: the window additionally rotates 180 degrees in the plane
//           over the whole animation, so the animation loops seamlessly
//   ease:   1: each 90-degree tilt uses smoothstep timing (3t^2-2t^3)
//           instead of a constant angular speed, so the window settles
//           at every face and the rotation axis switches are not visible
//           2: quaternion Catmull-Rom path through the 6 face poses: the
//           rotation axis blends continuously between the tilts (cruise,
//           no pause at the faces)
//   default: 0,0
class SixSidePath : public FlightPath
{
public:
	explicit SixSidePath(const std::vector<double>& params);

	WindowPose poseAt(unsigned frame, unsigned frameCount) const override;
	[[nodiscard]] const char* name() const override { return "six_side"; }

private:
	const bool rotate;
	const int ease;

	// for ease==2: Catmull-Rom spline path:
	std::array<Quat, 7> cr_qk{};   // orientation quaternions at the 7 keyframes K0..K6 (K6 = start face rotated 180 degrees)
	std::array<Vec3, 7> cr_tk{};   // corner translations at K0..K6
	std::array<Quat, 2> cr_qend{}; // quaternions at t=-1 (=K5) and t=7 (=K1), with signs aligned to their neighbors
	std::array<Vec3, 2> cr_tend{}; // corner translations at t=-1 (=K5) and t=7 (=K1)
	std::vector<double> cr_arclen; // cumulative path length for the constant-speed parameterization
	void build_catmull_rom_path();

	// evaluates the periodic Catmull-Rom spline (orientation quaternion and
	// corner translation) at path position t, given in segment units:
	// t = seg + tau, seg in 0..5, tau in [0,1). Raw evaluation with the
	// spline's own timing; pose_catmull_rom_spline() applies the arc-length
	// reparameterization on top
	std::pair<Quat, Vec3> cr_pose_at(double t) const;

	// window pose on the classic flight: the window swings 90 degrees about a
	// cube edge per segment like a door about its hinge (the hinge edge is
	// the rotation axis), ease 0 = constant angular speed, ease 1 = smoothstep
	WindowPose pose_hinge(double t) const;

	WindowPose pose_catmull_rom_spline(double t) const;

	void dumpPathData(std::ostream&, unsigned frameCount) const override;
};

// random wander: the window center travels along a closed Catmull-Rom
// spline through randomly generated keyframes (centers uniform in the unit
// cube, random orientations), reparameterized by arc length for a constant
// cruise speed; the loop is seamless by construction
// _params: [keyframes][,seed][,scale]  (default: 6,0,1.0; keyframes >= 3)
class WanderPath : public FlightPath
{
public:
	explicit WanderPath(const std::vector<double>& params);

	WindowPose poseAt(unsigned frame, unsigned frameCount) const override;
	[[nodiscard]] const char* name() const override { return "wander"; }

private:
	const unsigned keyframes;
	const double scale;
	std::vector<Vec3> kf_center;  // keyframe centers in the unit cube
	std::vector<Quat> kf_rot;     // keyframe orientation quaternions, signs aligned
	std::vector<double> arclen;   // cumulative path length for the constant-speed parameterization
	// raw periodic Catmull-Rom evaluation at path position t in [0, keyframes)
	std::pair<Quat, Vec3> spline_pose(double t) const;

	void dumpPathData(std::ostream&, unsigned frameCount) const override;
};

// rotor: the (A,B) slice at C=0.5 (A vertical, B horizontal in the image)
// spins in place about an axis through the cube center: the window performs
// a whole number of full turns over the animation, so the loop is seamless
// by construction
// _params: [ax,ay,az][,turns]  (default 1,0,0,1: the A axis, one full turn)
class RotorPath : public FlightPath
{
public:
	explicit RotorPath(const std::vector<double>& params);

	WindowPose poseAt(unsigned frame, unsigned frameCount) const override;
	[[nodiscard]] const char* name() const override { return "rotor"; }

private:
	const Vec3 axis;    // normalized rotation axis
	const double turns; // number of full turns over the animation (>= 1)
};


class Circle : public SimpleFractalType
{
public:
	Circle(const Dimension& _a, const Dimension& _b, const Dimension& _c, double _d, double _e)
	: SimpleFractalType(_a, _b, _c, _d, _e)
	{}

	void per_image(double values[5], unsigned frame) const override;
	[[nodiscard]] const char* name() const override { return "circle"; }
};


class Sphere : public SimpleFractalType
{
public:
	Sphere(const Dimension& _a, const Dimension& _b, const Dimension& _c, double _d, double _e, const std::vector<double>& _params)
	: SimpleFractalType(_a, _b, _c, _d, _e)
	, center_a((a.max+a.min)/2), radius_a((a.max-a.min)/2)
	, center_b((b.max+b.min)/2), radius_b((b.max-b.min)/2)
	, center_c((c.max+c.min)/2), radius_c((c.max-c.min)/2)
	, sc_line{ calculate_line_vector()}, sc_column{ calculate_column_vector()}
	, radius_de(_params.size()>1 ? _params[0] : 0.5)
	{}

	void per_image(double values[5], unsigned frame) const override;
	void per_line (double values[5], unsigned frame, unsigned line) const override;
	void per_pixel(double values[5], unsigned frame, unsigned line, unsigned column) const override;

private:
	[[nodiscard]] std::vector<SinCos> calculate_line_vector() const;
	[[nodiscard]] std::vector<SinCos> calculate_column_vector() const;

	const double center_a, radius_a, center_b, radius_b, center_c, radius_c;
	const std::vector<SinCos> sc_line;
	const std::vector<SinCos> sc_column;
	const double radius_de;
};


class Tileable : public SimpleFractalType
{
public:
	Tileable(const Dimension& _a, const Dimension& _b, const Dimension& _c, double _d, double _e)
	: SimpleFractalType(_a, _b, _c, _d, _e)
	, center_a((a.max+a.min)/2), radius_a((a.max-a.min)/2)
	, center_b((b.max+b.min)/2), radius_b((b.max-b.min)/2)
	, sin_line{ calculate_sin_line()}, cos_column{ calculate_cos_column()}
	{}

	void per_line (double values[5], unsigned frame, unsigned line) const override;
	void per_pixel(double values[5], unsigned frame, unsigned line, unsigned column) const override;
	[[nodiscard]] const char* name() const override { return "tileable"; }

private:
	[[nodiscard]] std::vector<double> calculate_sin_line() const;
	[[nodiscard]] std::vector<double> calculate_cos_column() const;

	const double center_a, radius_a, center_b, radius_b;
	const std::vector<double> sin_line;
	const std::vector<double> cos_column;
};


class TileableLoop : public Tileable
{
public:
	TileableLoop(const Dimension& _a, const Dimension& _b, const Dimension& _c, double _d, double _e)
	: Tileable(_a, _b, _c, _d, _e)
	{}

	void per_image(double values[5], unsigned frame) const override;
	[[nodiscard]] const char* name() const override { return "tileable-loop"; }
};

class Zoom : public SimpleFractalType
{
public:
	// _params: total zoom factor for the whole animation (final frame scale relative to frame 0),
	//          total rotation in degrees for the whole animation (default 0.1, 360)
	Zoom(const Dimension& _a, const Dimension& _b, const Dimension& _c, double _d, double _e, const std::vector<double>& _params)
	: SimpleFractalType(_a, _b, _c, _d, _e)
	, center_a((a.max+a.min)/2), center_b((b.max+b.min)/2), center_c((c.max+c.min)/2)
	, zoom_total(_params.size()>0 ? _params[0] : 0.1)
	, rot_total(_params.size()>1 ? _params[1] * M_PI/180.0 : 2*M_PI)
	, cache_frame(~0u), a_x(0.0), a_y(0.0), b_x(0.0), b_y(0.0)
	{}

	void per_image(double values[5], unsigned frame) const override;
	void per_line (double values[5], unsigned frame, unsigned line) const override;
	void per_pixel(double values[5], unsigned frame, unsigned line, unsigned column) const override;

	// (a, b) at normalized window coordinates x, y in [-0.5, 0.5]; uses the
	// per-frame coefficients cached by per_image
	void window_ab(double x, double y, double& a, double& b) const;

	[[nodiscard]] const char* name() const override { return "zoom"; }

private:
	const double center_a, center_b, center_c;
	const double zoom_total, rot_total;
	// per-frame rotation/scale coefficients, cached by per_image (called once per frame before the parallel pixel loop)
	mutable unsigned cache_frame;
	mutable double a_x, a_y, b_x, b_y;
};

class Wavy : public SimpleFractalType
{
public:
	// _params: frequency_a (waves per B axis), amplitude_a (ratio of image size), phase_a (degrees),
	//          [frequency_b, amplitude_b, phase_b] (B defaults to the A values)
	//          default triple: 1, 0.02, 0 (360 degrees = one full wave)
	Wavy(const Dimension& _a, const Dimension& _b, const Dimension& _c, double _d, double _e, const std::vector<double>& _params)
	: SimpleFractalType(_a, _b, _c, _d, _e)
	, freq_a(_params.size()>0 ? _params[0] : 1.0)
	, amp_a_ratio(_params.size()>1 ? _params[1] : 0.02)
	, phase_a(2.0*M_PI * (_params.size()>2 ? _params[2] : 0.0) / 360.0)
	, freq_b(_params.size()>3 ? _params[3] : freq_a)
	, amp_b_ratio(_params.size()>4 ? _params[4] : amp_a_ratio)
	, phase_b(_params.size()>5 ? 2.0*M_PI*_params[5]/360.0 : phase_a)
	, amp_a(amp_a_ratio * (a.max-a.min))
	, amp_b(amp_b_ratio * (b.max-b.min))
	, k_a(2.0*M_PI*freq_a/b.size)
	, k_b(2.0*M_PI*freq_b/a.size)
	{}

	void per_line (double values[5], unsigned frame, unsigned line) const override;
	void per_pixel(double values[5], unsigned frame, unsigned line, unsigned column) const override;
	[[nodiscard]] const char* name() const override { return "wavy"; }

private:
	const double freq_a, amp_a_ratio, phase_a;
	const double freq_b, amp_b_ratio, phase_b;
	// phases in radians (input in degrees)
	// amplitude as fraction of the A/B parameter range
	const double amp_a, amp_b;
	// angular frequency, radians per pixel (A wobbles along columns, B along lines)
	const double k_a, k_b;
};

class Noise : public SimpleFractalType
{
public:
	// _params: frequency (noise cells per image axis), amplitude_a, amplitude_b (ratio of image size),
	//          [seed] (default 3, 0.333, 0.333, 0)
	Noise(const Dimension& _a, const Dimension& _b, const Dimension& _c, double _d, double _e, const std::vector<double>& _params)
	: SimpleFractalType(_a, _b, _c, _d, _e)
	, freq(_params.size()>0 ? _params[0] : 3.0)
	, amp_a((_params.size()>1 ? _params[1] : 0.333) * (a.max-a.min))
	, amp_b((_params.size()>2 ? _params[2] : 0.333) * (b.max-b.min))
	, perlin(_params.size()>3 ? unsigned(_params[3]) : 0)
	{}

	void per_line (double values[5], unsigned frame, unsigned line) const override;
	void per_pixel(double values[5], unsigned frame, unsigned line, unsigned column) const override;
	[[nodiscard]] const char* name() const override { return "noise"; }

private:
	const double freq, amp_a, amp_b;
	const detail::Perlin perlin;
};

class Inversion : public SimpleFractalType
{
public:
	// _params: [center_a, center_b] (default window center),
	//          [radius] (default half of the A range, i.e. "half the image size")
	Inversion(const Dimension& _a, const Dimension& _b, const Dimension& _c, double _d, double _e, const std::vector<double>& _params)
	: SimpleFractalType(_a, _b, _c, _d, _e)
	, center_a(_params.size()>0 ? _params[0] : (a.max+a.min)/2)
	, center_b(_params.size()>1 ? _params[1] : (b.max+b.min)/2)
	, radius(_params.size()>2 ? _params[2] : (a.max-a.min)/2)
	{}

	void per_pixel(double values[5], unsigned frame, unsigned line, unsigned column) const override;
	[[nodiscard]] const char* name() const override { return "inversion"; }

private:
	const double center_a, center_b, radius;
};

// factory: creates the fractal type named by the command line string
// (case-insensitive). Throws std::invalid_argument for an unknown type or
// invalid parameters. _warp is only used by the flight types (6sides,
// wander, rotor), nullptr for all other types.
std::unique_ptr<FractalType> make_fractal_type(std::string_view type,
	const Dimension& a, const Dimension& b, const Dimension& c, double d, double e,
	const std::vector<double>& params, std::unique_ptr<Warp> warp = nullptr);

// factory: creates the warp named by the command line string (case-
// insensitive). Throws std::invalid_argument for an unknown warp or invalid
// parameters. With _animated the warp's main effect ramps up linearly over
// the animation (see Warp); not supported by the "inversion" and "zoom"
// warps (throws).
std::unique_ptr<Warp> make_warp(std::string_view warp,
	const std::vector<double>& params, bool animated = false);

// factory: creates the flight path (window poses only) named by the command
// line string (case-insensitive). Throws std::invalid_argument for all
// types that are not FlightPath subclasses.
std::unique_ptr<FlightPath> make_flight_path(std::string_view type,
	const std::vector<double>& params);

#endif // FRACTAL_TYPE_HH
