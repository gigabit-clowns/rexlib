// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <backends/cpu/em/parameters/ctf_optics/sine_run.hpp>

#include <backends/cpu/loops/strides/strided_pointer_iterator.hpp>
#include <backends/cpu/numerical/elementary_run_functions.hpp>

#include <cmath>
#include <cstddef>
#include <vector>

using namespace rexlib::cpu;
using Catch::Matchers::WithinULP;

TEST_CASE(
	"evaluate_sine_run should write the sine of the phase of every sample",
	"[sine_run]"
)
{
	// Below, at and past the size of a block.
	const auto count = GENERATE(as<std::size_t>(), 0, 1, 63, 64, 65, 200);

	std::vector<double> values(count + 1, -7);
	evaluate_sine_run<double>(
		resolve_run_function<double>(unary_elementary_function::sin),
		[](double offset) { return 0.5 + 0.01 * offset; },
		count,
		values.data()
	);

	for (std::size_t i = 0; i < count; ++i)
	{
		const auto expected = std::sin(0.5 + 0.01 * static_cast<double>(i));
		CHECK_THAT( values[i], WithinULP(expected, 4) );
	}
	CHECK( values[count] == -7 );
}

TEST_CASE(
	"evaluate_sine_run should write only the elements its stride reaches",
	"[sine_run]"
)
{
	std::vector<float> values(300, -7);
	evaluate_sine_run<float>(
		resolve_run_function<float>(unary_elementary_function::sin),
		[](float offset) { return offset; },
		100,
		make_strided_pointer_iterator(values.data(), std::ptrdiff_t(3))
	);

	for (std::size_t i = 0; i < values.size(); ++i)
	{
		const auto expected = i % 3 == 0
			? std::sin(static_cast<float>(i / 3))
			: -7.0f;
		CHECK_THAT( values[i], WithinULP(expected, 4) );
	}
}
