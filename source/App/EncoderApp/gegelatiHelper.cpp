#define _USE_MATH_DEFINES // To get M_PI
#include <math.h>

#include "gegelatiHelper.h"

void fillInstructionSet(Instructions::Set& set) {
	auto minus = [](double a, double b) -> double { return a - b; };
	auto add = [](double a, double b) -> double { return a + b; };
	auto mult = [](double a, double b) -> double { return a * b; };
	auto div = [](double a, double b) -> double { return a / b; };
	auto max = [](double a, double b) -> double { return std::max(a, b); };
	auto ln = [](double a) -> double { return std::log(a); };
	auto exp = [](double a) -> double { return std::exp(a); };
	auto cos = [](double a) -> double { return std::cos(a); };
	auto sin = [](double a) -> double { return std::sin(a); };
	auto tan = [](double a) -> double { return std::tan(a); };
	auto pi = [](double a) -> double { return M_PI; };
	auto sobelMagn = [](const int16_t a[3][3])->double {
		double result = 0.0;
		double gx =
			-a[0][0] + a[0][2]
			- 2.0 * a[1][0] + 2.0 * a[1][2]
			- a[2][0] + a[2][2];
		double gy = -a[0][0] - 2.0 * a[0][1] - a[0][2]
			+ a[2][0] + 2.0 * a[2][1] + a[2][2];
		result = sqrt(gx * gx + gy * gy);
		return result;
	};

	auto sobelDir = [](const int16_t a[3][3])->double {
		double result = 0.0;
		double gx =
			-a[0][0] + a[0][2]
			- 2.0 * a[1][0] + 2.0 * a[1][2]
			- a[2][0] + a[2][2];
		double gy = -a[0][0] - 2.0 * a[0][1] - a[0][2]
			+ a[2][0] + 2.0 * a[2][1] + a[2][2];
		result = std::atan(gy / gx);
		return result;
	};

	set.add(std::make_shared<Instructions::LambdaInstruction<double, double, double>>(minus));	// 0
	set.add(std::make_shared<Instructions::LambdaInstruction<double, double, double>>(add));	// 1
	set.add(std::make_shared<Instructions::LambdaInstruction<double, double, double>>(mult));	// 2
	set.add(std::make_shared<Instructions::LambdaInstruction<double, double, double>>(div));	// 3
	set.add(std::make_shared<Instructions::LambdaInstruction<double, double, double>>(max));	// 4
	set.add(std::make_shared<Instructions::LambdaInstruction<double, double>>(exp));			// 5
	set.add(std::make_shared<Instructions::LambdaInstruction<double, double>>(ln));				// 6
	set.add(std::make_shared<Instructions::LambdaInstruction<double, double>>(cos));			// 7
	set.add(std::make_shared<Instructions::LambdaInstruction<double, double>>(sin));			// 8
	set.add(std::make_shared<Instructions::LambdaInstruction<double, double>>(tan));			// 9

	set.add(std::make_shared<Instructions::LambdaInstruction<double, double>>(pi));				// 10

	set.add(std::make_shared<Instructions::LambdaInstruction<double, const int16_t[3][3]>>(sobelMagn));	// 11 
	set.add(std::make_shared<Instructions::LambdaInstruction<double, const int16_t[3][3]>>(sobelDir));	// 12
}


const char* GetEnv(const char* tag, const char* def) noexcept {
	const char* ret = std::getenv(tag);
	return ret ? ret : def;
}