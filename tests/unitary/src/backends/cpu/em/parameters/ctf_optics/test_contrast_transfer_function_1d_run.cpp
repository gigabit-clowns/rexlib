// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <backends/cpu/em/parameters/ctf_optics/contrast_transfer_function_1d_run.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/numerical/elementary_run_functions.hpp>
#include <rexlib/em/parameters/ctf_optics/make_ctf_phase_coefficients.hpp>

#include <cstddef>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;
using Catch::Matchers::WithinAbs;

TEST_CASE(
	"evaluate_run should evaluate a run of frequencies as the function does "
	"each of them",
	"[contrast_transfer_function_1d_run]"
)
{
	const portable::contrast_transfer_function_1d<double> ctf(
		make_ctf_phase_coefficients(em::ctf_optics(300, 2.7, 0.1), 1.2, 256),
		18000,
		0.3
	);

	std::vector<double> values(100);
	const auto sine =
		resolve_run_function<double>(unary_elementary_function::sin);
	evaluate_run(sine, ctf, 5.0, values.size(), values.data());

	for (std::size_t i = 0; i < values.size(); ++i)
	{
		const auto expected = ctf(5.0 + static_cast<double>(i));
		CHECK_THAT( values[i], WithinAbs(expected, 1e-12) );
	}
}
