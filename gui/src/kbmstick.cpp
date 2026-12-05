// SPDX-License-Identifier: LicenseRef-AGPL-3.0-only-OpenSSL

#include "kbmstick.h"

#include <algorithm>
#include <cmath>

namespace kbm
{

static double Clamp01(double v) { return std::min(1.0, std::max(0.0, v)); }

ResponseCurve::ResponseCurve()
{
	points = { {0.0, 0.0}, {1.0, 1.0} };
}

void ResponseCurve::Set(std::vector<CurvePoint> p)
{
	for(auto &pt : p)
	{
		pt.in = Clamp01(pt.in);
		pt.out = Clamp01(pt.out);
	}
	std::sort(p.begin(), p.end(), [](const CurvePoint &a, const CurvePoint &b) { return a.in < b.in; });
	if(p.empty() || p.front().in > 0.0)
		p.insert(p.begin(), {0.0, 0.0});
	if(p.back().in < 1.0)
		p.push_back({1.0, p.back().out});
	// enforce monotonic output so a faster mouse never turns slower
	for(size_t i = 1; i < p.size(); i++)
		p[i].out = std::max(p[i].out, p[i - 1].out);
	points = std::move(p);
}

ResponseCurve ResponseCurve::FromExponent(double exponent, int samples)
{
	exponent = std::max(0.1, std::min(10.0, exponent));
	samples = std::max(2, samples);
	std::vector<CurvePoint> p;
	for(int i = 0; i <= samples; i++)
	{
		double x = (double)i / samples;
		p.push_back({x, std::pow(x, exponent)});
	}
	ResponseCurve c;
	c.Set(p);
	return c;
}

double ResponseCurve::Eval(double x) const
{
	x = Clamp01(x);
	for(size_t i = 1; i < points.size(); i++)
	{
		const auto &a = points[i - 1];
		const auto &b = points[i];
		if(x <= b.in)
		{
			double span = b.in - a.in;
			if(span <= 0.0)
				return b.out;
			return a.out + (b.out - a.out) * (x - a.in) / span;
		}
	}
	return points.back().out;
}

int16_t ToAxis(double v)
{
	v = std::max(-1.0, std::min(1.0, v));
	return (int16_t)std::lround(v * 32767.0);
}

StickValue MouseStick::Process(int64_t dx, int64_t dy, double dt_sec, bool aiming)
{
	StickValue target;
	if((dx != 0 || dy != 0) && dt_sec > 0.0 && config.counts_per_sec_full > 0.0)
	{
		double mult = aiming ? config.aim_multiplier : 1.0;
		double vx = (double)dx / dt_sec / config.counts_per_sec_full * config.sens_x * mult;
		double vy = (double)dy / dt_sec / config.counts_per_sec_full * config.sens_y * mult;
		if(config.invert_y)
			vy = -vy;
		double mag = std::sqrt(vx * vx + vy * vy);
		if(mag > config.input_deadzone)
		{
			// rescale so the input deadzone does not create a jump
			double in = Clamp01((mag - config.input_deadzone) / std::max(1e-9, 1.0 - config.input_deadzone));
			double shaped = config.curve.Eval(in);
			double adz = std::max(0.0, std::min(0.9, config.anti_deadzone));
			double out = shaped > 0.0 ? adz + (1.0 - adz) * shaped : 0.0;
			out = std::min(out, Clamp01(config.max_output));
			target.x = vx / mag * out;
			target.y = vy / mag * out;
		}
	}

	double s = std::max(0.0, std::min(0.95, config.smoothing));
	if(s <= 0.0)
	{
		smoothed = target;
	}
	else
	{
		smoothed.x = smoothed.x * s + target.x * (1.0 - s);
		smoothed.y = smoothed.y * s + target.y * (1.0 - s);
		// snap to neutral once the residual is below what the game can see
		if(target.x == 0.0 && target.y == 0.0 && std::hypot(smoothed.x, smoothed.y) < 0.01)
			smoothed = {};
	}
	return smoothed;
}

void KeyStick::SetKey(Dir d, bool pressed)
{
	down[(int)d] = pressed;
	if(pressed)
	{
		if(d == Dir::Up || d == Dir::Down)
			last_vertical = d;
		else
			last_horizontal = d;
	}
}

StickValue KeyStick::Value() const
{
	StickValue v;
	bool up = down[(int)Dir::Up], dn = down[(int)Dir::Down];
	bool lf = down[(int)Dir::Left], rt = down[(int)Dir::Right];
	if(up && dn)
		v.y = last_vertical == Dir::Up ? -1.0 : 1.0;
	else if(up)
		v.y = -1.0;
	else if(dn)
		v.y = 1.0;
	if(lf && rt)
		v.x = last_horizontal == Dir::Left ? -1.0 : 1.0;
	else if(lf)
		v.x = -1.0;
	else if(rt)
		v.x = 1.0;
	if(v.x != 0.0 && v.y != 0.0)
	{
		v.x *= 0.70710678118654752440;
		v.y *= 0.70710678118654752440;
	}
	v.x *= scale;
	v.y *= scale;
	return v;
}

void KeyStick::Reset()
{
	for(auto &d : down)
		d = false;
	scale = 1.0;
}

}
