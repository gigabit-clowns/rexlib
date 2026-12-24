// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <backends/cpu/em/programs/optics/ctf_2d/ctf_2d_map_kernel.hpp>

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

portable::contrast_transfer_function_2d<double> make_function(
	std::size_t extent
)
{
	return portable::contrast_transfer_function_2d<double>(
		make_ctf_phase_coefficients(em::ctf_optics(300, 2.7, 0.1), 1.5, extent),
		18000, 12000, 0.6, 0.3
	);
}

double row_frequency(std::size_t row, std::size_t extent)
{
	return row < (extent + 1) / 2
		? static_cast<double>(row)
		: static_cast<double>(row) - static_cast<double>(extent);
}

} // anonymous namespace

TEST_CASE(
	"ctf_2d_map_kernel should evaluate the CTF along a row",
	"[ctf_2d_map_kernel]"
)
{
	const std::size_t extent = 9;
	const auto row = GENERATE(as<std::size_t>(), 0, 4, 5, 8);
	const auto function = make_function(extent);
	const ctf_2d_map_kernel<double> kernel(
		resolve_run_function<double>(unary_elementary_function::sin),
		function,
		extent
	);
	const std::array<std::ptrdiff_t, 2> position = {{
		static_cast<std::ptrdiff_t>(row), 1
	}};

	std::vector<double> values(4);
	kernel(
		std::make_tuple(values.data()),
		std::make_tuple(contiguous_stride_tag()),
		values.size(),
		multidimensional_index(2, 1).rebased(position.data())
	);

	for (std::size_t i = 0; i < values.size(); ++i)
	{
		const auto expected = function(
			1.0 + static_cast<double>(i),
			row_frequency(row, extent)
		);
		CHECK_THAT( values[i], WithinAbs(expected, 1e-12) );
	}
}

TEST_CASE(
	"ctf_2d_map_kernel should evaluate the CTF along a column, through the "
	"first negative frequency",
	"[ctf_2d_map_kernel]"
)
{
	const auto extent = GENERATE(as<std::size_t>(), 8, 9, 300);
	const auto first = GENERATE(as<std::size_t>(), 0, 3, 5, 7);
	const auto function = make_function(extent);
	const ctf_2d_map_kernel<double> kernel(
		resolve_run_function<double>(unary_elementary_function::sin),
		function,
		extent
	);
	const std::array<std::ptrdiff_t, 2> position = {{
		static_cast<std::ptrdiff_t>(first), 2
	}};

	const auto count = extent - first;
	std::vector<double> values(2 * count, -7);
	kernel(
		std::make_tuple(values.data()),
		std::make_tuple(std::ptrdiff_t(2)),
		count,
		multidimensional_index(2, 0).rebased(position.data())
	);

	for (std::size_t i = 0; i < count; ++i)
	{
		const auto expected = function(2, row_frequency(first + i, extent));
		CHECK_THAT( values[2 * i], WithinAbs(expected, 1e-12) );
		CHECK( values[2 * i + 1] == -7 );
	}
}

TEST_CASE(
	"ctf_2d_map_kernel should evaluate part of a column that stays below the "
	"first negative frequency",
	"[ctf_2d_map_kernel]"
)
{
	const auto function = make_function(16);
	const ctf_2d_map_kernel<double> kernel(
		resolve_run_function<double>(unary_elementary_function::sin),
		function,
		16
	);
	const std::array<std::ptrdiff_t, 2> position = {{ 2, 0 }};

	std::vector<double> values(4);
	kernel(
		std::make_tuple(values.data()),
		std::make_tuple(contiguous_stride_tag()),
		3,
		multidimensional_index(2, 0).rebased(position.data())
	);

	for (std::size_t i = 0; i < 3; ++i)
	{
		const auto expected = function(0, 2.0 + static_cast<double>(i));
		CHECK_THAT( values[i], WithinAbs(expected, 1e-12) );
	}
	CHECK( values[3] == 0 );
}

TEST_CASE(
	"ctf_2d_map_kernel should evaluate the only element of a traversal with "
	"no axis",
	"[ctf_2d_map_kernel]"
)
{
	const auto function = make_function(1);
	const ctf_2d_map_kernel<double> kernel(
		resolve_run_function<double>(unary_elementary_function::sin),
		function,
		1
	);
	const std::array<std::ptrdiff_t, 2> position = {{ 0, 0 }};

	double value = -7;
	kernel(
		std::make_tuple(&value),
		std::make_tuple(contiguous_stride_tag()),
		1,
		multidimensional_index(2, 2).rebased(position.data())
	);

	CHECK_THAT( value, WithinAbs(function(0, 0), 1e-12) );
}
