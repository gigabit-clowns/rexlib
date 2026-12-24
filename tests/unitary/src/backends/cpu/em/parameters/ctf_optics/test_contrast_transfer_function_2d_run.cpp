// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <backends/cpu/em/parameters/ctf_optics/contrast_transfer_function_2d_run.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/numerical/elementary_run_functions.hpp>
#include <rexlib/em/parameters/ctf_optics/make_ctf_phase_coefficients.hpp>

#include <cstddef>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;
using Catch::Matchers::WithinAbs;

TEST_CASE(
	"evaluate_run_along_x and evaluate_run_along_y should evaluate a run of "
	"frequencies as the function does each of them",
	"[contrast_transfer_function_2d_run]"
)
{
	const portable::contrast_transfer_function_2d<double> ctf(
		make_ctf_phase_coefficients(em::ctf_optics(300, 2.7, 0.1), 1.2, 256),
		18000, 12000, 0.6, 0.3
	);

	const auto sine =
		resolve_run_function<double>(unary_elementary_function::sin);
	std::vector<double> values(100);
	evaluate_run_along_x(
		sine,
		ctf,
		3.0,
		-60.0,
		values.size(),
		values.data()
	);
	for (std::size_t i = 0; i < values.size(); ++i)
	{
		const auto expected = ctf(3.0 + static_cast<double>(i), -60);
		CHECK_THAT( values[i], WithinAbs(expected, 1e-12) );
	}

	evaluate_run_along_y(
		sine,
		ctf,
		3.0,
		-60.0,
		values.size(),
		values.data()
	);
	for (std::size_t i = 0; i < values.size(); ++i)
	{
		const auto expected = ctf(3, -60.0 + static_cast<double>(i));
		CHECK_THAT( values[i], WithinAbs(expected, 1e-12) );
	}
}
