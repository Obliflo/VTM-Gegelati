#define _USE_MATH_DEFINES // To get M_PI
#include <math.h>

#include "instructions.h"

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

	set.add(std::make_shared<Instructions::LambdaInstruction<double, double, double>>(minus));
	set.add(std::make_shared<Instructions::LambdaInstruction<double, double, double>>(add));
	set.add(std::make_shared<Instructions::LambdaInstruction<double, double, double>>(mult));
	set.add(std::make_shared<Instructions::LambdaInstruction<double, double, double>>(div));
	set.add(std::make_shared<Instructions::LambdaInstruction<double, double, double>>(max));
	set.add(std::make_shared<Instructions::LambdaInstruction<double, double>>(exp));
	set.add(std::make_shared<Instructions::LambdaInstruction<double, double>>(ln));
	set.add(std::make_shared<Instructions::LambdaInstruction<double, double>>(cos));
	set.add(std::make_shared<Instructions::LambdaInstruction<double, double>>(sin));
	set.add(std::make_shared<Instructions::LambdaInstruction<double, double>>(tan));

	set.add(std::make_shared<Instructions::LambdaInstruction<double, double>>(pi));
}
