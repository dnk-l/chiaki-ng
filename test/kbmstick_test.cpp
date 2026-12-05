// SPDX-License-Identifier: LicenseRef-AGPL-3.0-only-OpenSSL
// Standalone tests for the keyboard/mouse -> stick engine. Build: c++ -std=c++17 -Igui/include gui/src/kbmstick.cpp test/kbmstick_test.cpp

#include "kbmstick.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>

using namespace kbm;

static int failures = 0;
#define CHECK(cond) do { if(!(cond)) { std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); failures++; } } while(0)
static bool Near(double a, double b, double eps = 1e-6) { return std::fabs(a - b) < eps; }

static void TestCurve()
{
	ResponseCurve id;
	CHECK(Near(id.Eval(0.0), 0.0));
	CHECK(Near(id.Eval(0.5), 0.5));
	CHECK(Near(id.Eval(2.0), 1.0));

	ResponseCurve sq = ResponseCurve::FromExponent(2.0, 64);
	CHECK(std::fabs(sq.Eval(0.5) - 0.25) < 0.01);

	ResponseCurve m;
	m.Set({ {0.5, 0.8}, {0.25, 0.9} }); // non-monotonic input is repaired
	double prev = -1;
	for(int i = 0; i <= 100; i++)
	{
		double v = m.Eval(i / 100.0);
		CHECK(v >= prev);
		prev = v;
	}
}

static void TestMouseStick()
{
	MouseStickConfig c;
	c.counts_per_sec_full = 1000.0;
	c.anti_deadzone = 0.0;
	MouseStick ms(c);

	// no movement -> neutral
	StickValue v = ms.Process(0, 0, 0.008, false);
	CHECK(v.x == 0.0 && v.y == 0.0);

	// 4 counts in 8 ms = 500 counts/s = half deflection
	v = ms.Process(4, 0, 0.008, false);
	CHECK(Near(v.x, 0.5));
	CHECK(Near(v.y, 0.0));

	// return to neutral the very next tick without smoothing
	v = ms.Process(0, 0, 0.008, false);
	CHECK(v.x == 0.0 && v.y == 0.0);

	// saturation, direction preserved on the unit circle
	v = ms.Process(100, 100, 0.008, false);
	CHECK(Near(std::hypot(v.x, v.y), 1.0));
	CHECK(Near(v.x, v.y));

	// aim multiplier halves the speed
	c.aim_multiplier = 0.5;
	ms.SetConfig(c);
	v = ms.Process(4, 0, 0.008, true);
	CHECK(Near(v.x, 0.25));

	// anti deadzone: tiny movement jumps past the game's deadzone
	c.anti_deadzone = 0.2;
	c.aim_multiplier = 1.0;
	ms.SetConfig(c);
	v = ms.Process(1, 0, 1.0, false);
	CHECK(v.x > 0.2 && v.x < 0.21);

	// independent axis sensitivity + invert
	c.anti_deadzone = 0.0;
	c.sens_x = 1.0;
	c.sens_y = 0.5;
	c.invert_y = true;
	ms.SetConfig(c);
	v = ms.Process(0, 4, 0.008, false);
	CHECK(Near(v.y, -0.25));

	// max output clamp
	c.max_output = 0.8;
	ms.SetConfig(c);
	v = ms.Process(1000, 0, 0.008, false);
	CHECK(Near(v.x, 0.8));

	// smoothing decays to exactly neutral after movement stops
	c = MouseStickConfig();
	c.smoothing = 0.5;
	ms.SetConfig(c);
	ms.Reset();
	ms.Process(1000, 0, 0.008, false);
	int ticks = 0;
	do { v = ms.Process(0, 0, 0.008, false); ticks++; } while((v.x != 0.0 || v.y != 0.0) && ticks < 100);
	CHECK(ticks < 20);

	// integer conversion
	CHECK(ToAxis(1.0) == 32767);
	CHECK(ToAxis(-1.0) == -32767);
	CHECK(ToAxis(0.0) == 0);
	CHECK(ToAxis(5.0) == 32767);
}

static void TestKeyStick()
{
	KeyStick k;
	StickValue v = k.Value();
	CHECK(v.x == 0.0 && v.y == 0.0);

	k.SetKey(Dir::Up, true);
	v = k.Value();
	CHECK(Near(v.y, -1.0) && v.x == 0.0);

	k.SetKey(Dir::Right, true);
	v = k.Value();
	CHECK(Near(std::hypot(v.x, v.y), 1.0));
	CHECK(v.x > 0 && v.y < 0);

	// opposite keys: last pressed wins
	k.SetKey(Dir::Down, true);
	v = k.Value();
	CHECK(v.y > 0);
	k.SetKey(Dir::Down, false);
	v = k.Value();
	CHECK(v.y < 0);

	k.SetScale(0.5);
	v = k.Value();
	CHECK(Near(std::hypot(v.x, v.y), 0.5));

	k.Reset();
	v = k.Value();
	CHECK(v.x == 0.0 && v.y == 0.0);
}

int main()
{
	TestCurve();
	TestMouseStick();
	TestKeyStick();
	if(failures)
	{
		std::printf("%d failure(s)\n", failures);
		return EXIT_FAILURE;
	}
	std::printf("kbmstick: all tests passed\n");
	return EXIT_SUCCESS;
}
