// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <backends/cpu/em/programs/optics/ctf_1d/ctf_1d_map_kernel.hpp>

#include <rexlib/em/parameters/ctf_optics/make_ctf_phase_coefficients.hpp>
#include <backends/cpu/loops/strides/inner_loop_stride_dispatch.hpp>
#include <backends/cpu/numerical/elementary_run_functions.hpp>

#include <array>
#include <cstddef>
#include <tuple>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;
using Catch::Matchers::WithinAbs;

namespace
{

portable::contrast_transfer_function_1d<double> make_function()
{
	return portable::contrast_transfer_function_1d<double>(
		make_ctf_phase_coefficients(em::ctf_optics(300, 2.7, 0.1), 1.5, 200),
		18000,
		0.3
	);
}

} // anonymous namespace

TEST_CASE(
	"ctf_1d_map_kernel should evaluate the CTF from the position of the run",
	"[ctf_1d_map_kernel]"
)
{
	const auto function = make_function();
	const ctf_1d_map_kernel<double> kernel(
		resolve_run_function<double>(unary_elementary_function::sin),
		function
	);
	const std::array<std::ptrdiff_t, 1> position = {{ 7 }};

	std::vector<double> values(80);
	kernel(
		std::make_tuple(values.data()),
		std::make_tuple(contiguous_stride_tag()),
		values.size(),
		multidimensional_index(1, 0).rebased(position.data())
	);

	for (std::size_t i = 0; i < values.size(); ++i)
	{
		const auto expected = function(7.0 + static_cast<double>(i));
		CHECK_THAT( values[i], WithinAbs(expected, 1e-12) );
	}
}

TEST_CASE(
	"ctf_1d_map_kernel should honour the stride of the result",
	"[ctf_1d_map_kernel]"
)
{
	const auto function = make_function();
	const ctf_1d_map_kernel<double> kernel(
		resolve_run_function<double>(unary_elementary_function::sin),
		function
	);
	const std::array<std::ptrdiff_t, 1> position = {{ 0 }};

	std::vector<double> values(5, -7);
	kernel(
		std::make_tuple(values.data()),
		std::make_tuple(std::ptrdiff_t(2)),
		3,
		multidimensional_index(1, 0).rebased(position.data())
	);

	for (std::size_t i = 0; i < 3; ++i)
	{
		const auto expected = function(static_cast<double>(i));
		CHECK_THAT( values[2 * i], WithinAbs(expected, 1e-12) );
	}
	CHECK( values[1] == -7 );
	CHECK( values[3] == -7 );
}
