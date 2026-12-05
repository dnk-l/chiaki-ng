// SPDX-License-Identifier: LicenseRef-AGPL-3.0-only-OpenSSL
//
// Keyboard & mouse -> analog stick conversion engine.
// Pure C++ (no Qt, no Windows headers) so it can be unit tested on any platform.

#ifndef CHIAKI_KBMSTICK_H
#define CHIAKI_KBMSTICK_H

#include <cstdint>
#include <vector>

namespace kbm
{

struct CurvePoint
{
	double in;  // normalized input magnitude 0..1
	double out; // normalized output magnitude 0..1
};

// Piecewise linear response curve, monotonic. Points are sorted and clamped on Set().
class ResponseCurve
{
	public:
		ResponseCurve();                                   // identity
		void Set(std::vector<CurvePoint> points);
		static ResponseCurve FromExponent(double exponent, int samples = 16);
		const std::vector<CurvePoint> &Points() const { return points; }
		double Eval(double x) const;

	private:
		std::vector<CurvePoint> points;
};

struct MouseStickConfig
{
	// Mouse speed, in raw counts per second, that produces a full stick deflection at sensitivity 1.0.
	double counts_per_sec_full = 4000.0;
	double sens_x = 1.0;
	double sens_y = 1.0;
	double aim_multiplier = 0.6;     // applied while the aim button is held
	// Most games ignore small stick values (inner deadzone). Any non-zero movement is pushed past it.
	double anti_deadzone = 0.15;     // 0..0.9
	// Mouse movements below this normalized magnitude are ignored (sensor noise).
	double input_deadzone = 0.0;     // 0..0.5
	double max_output = 1.0;         // 0..1
	double smoothing = 0.0;          // 0 = off, up to 0.95 (exponential moving average factor)
	bool invert_y = false;
	ResponseCurve curve;
};

struct StickValue
{
	double x = 0.0; // -1..1, +x = right
	double y = 0.0; // -1..1, +y = down (PlayStation convention)
};

int16_t ToAxis(double v);

// Converts accumulated relative mouse motion into a right stick value, once per send tick.
class MouseStick
{
	public:
		explicit MouseStick(const MouseStickConfig &config = {}) : config(config) {}
		void SetConfig(const MouseStickConfig &c) { config = c; }
		const MouseStickConfig &Config() const { return config; }

		// dx/dy: raw counts accumulated since the previous call, dt_sec: time since the previous call.
		// When no movement happened the stick returns to neutral (immediately, or progressively if
		// smoothing is enabled).
		StickValue Process(int64_t dx, int64_t dy, double dt_sec, bool aiming);
		void Reset() { smoothed = {}; }

	private:
		MouseStickConfig config;
		StickValue smoothed;
};

enum class Dir { Up = 0, Down, Left, Right };

// Digital keys -> left stick. Opposite keys: the most recently pressed one wins.
// Diagonals are normalized onto the unit circle so they are not faster than straight lines.
class KeyStick
{
	public:
		void SetKey(Dir d, bool pressed);
		void SetScale(double s) { scale = s; } // e.g. 0.5 while a "walk" key is held
		StickValue Value() const;
		void Reset();

	private:
		bool down[4] = {false, false, false, false};
		Dir last_vertical = Dir::Up;
		Dir last_horizontal = Dir::Left;
		double scale = 1.0;
};

}

#endif // CHIAKI_KBMSTICK_H
