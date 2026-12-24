// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <backends/cpu/em/skeletons/half_spectrum_radial/half_spectrum_radial_average_kernel.hpp> // editorconfig-checker-disable-line

#include <backends/cpu/em/skeletons/half_spectrum_radial/half_spectrum_correlation_tally.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/em/skeletons/half_spectrum_radial/half_spectrum_power_tally.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/em/skeletons/half_spectrum_radial/half_spectrum_value_tally.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/loops/indices/element_index_tags.hpp>
#include <backends/cpu/loops/loop_schedule.hpp>

#include <core/layout/operand_core.hpp>

#include <rexlib/backends/cpu/hardware/thread_pool.hpp>
#include <rexlib/em/ops/spectrum/half_spectrum_radial_average_2d_operation.hpp> // editorconfig-checker-disable-line
#include <rexlib/em/ops/spectrum/half_spectrum_radial_average_3d_operation.hpp> // editorconfig-checker-disable-line

#include "fixtures/half_spectrum_cases.hpp"

#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;
using namespace rexlib::test;
using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;

namespace
{

template <typename T>
using average_kernel = half_spectrum_radial_average_kernel<
	half_spectrum_value_tally, T, T
>;

// A plan of any half spectrum: the kernel does not read it.
batched_core_layout_plan make_plan()
{
	return make_core_plan<em::half_spectrum_radial_average_3d_operation>(
		{ 3 }, { 4, 4, 3 }, no_index_tag()
	);
}

std::vector<double> make_values(std::size_t count)
{
	std::vector<double> values(count);
	for (std::size_t i = 0; i < count; ++i)
	{
		values[i] = 1.0 + static_cast<double>((i * 2654435761U) % 1009) / 64.0;
	}
	return values;
}

// The contiguous core of a half spectrum.
operand_core make_core(const std::vector<std::size_t> &extents)
{
	std::array<std::size_t, 3> core_extents{};
	std::array<std::ptrdiff_t, 3> core_strides{};
	std::ptrdiff_t stride = 1;
	for (auto axis = extents.size(); axis-- > 0;)
	{
		core_extents[axis] = extents[axis];
		core_strides[axis] = stride;
		stride *= static_cast<std::ptrdiff_t>(extents[axis]);
	}
	return operand_core(extents.size(), core_extents, core_strides);
}

// The mean of each shell over the full spectrum, element by element.
std::vector<double> average_reference(
	const std::vector<double> &values,
	const std::vector<std::size_t> &extents,
	std::size_t extent
)
{
	const auto shell_count = extent / 2 + 1;
	std::vector<double> sums(shell_count);
	std::vector<double> counts(shell_count);
	for (std::size_t position = 0; position < values.size(); ++position)
	{
		const auto indices = unravel(position, extents);
		const auto shell = reference_shell(indices, extent);
		if (shell >= shell_count)
		{
			continue;
		}

		const auto column = indices.back();
		const bool own_opposite = column == 0 || 2 * column == extent;
		const auto multiplicity = own_opposite ? 1.0 : 2.0;
		sums[shell] += multiplicity * values[position];
		counts[shell] += multiplicity;
	}

	for (std::size_t shell = 0; shell < shell_count; ++shell)
	{
		sums[shell] /= counts[shell];
	}
	return sums;
}

// The complex elements whose parts are consecutive values.
std::vector<std::complex<double>> pair_values(const std::vector<double> &parts)
{
	std::vector<std::complex<double>> values;
	for (std::size_t i = 0; i < parts.size(); i += 2)
	{
		values.emplace_back(parts[i], -parts[i + 1]);
	}
	return values;
}

template <typename T>
using correlation_kernel = half_spectrum_radial_average_kernel<
	half_spectrum_correlation_tally, T, std::complex<T>, std::complex<T>
>;

} // anonymous namespace

TEST_CASE(
	"half_spectrum_radial_average_kernel should average every shell of a "
	"half spectrum over the full spectrum",
	"[half_spectrum_radial_average_kernel]"
)
{
	const auto rank = GENERATE(as<std::size_t>(), 2, 3);
	const auto extent = GENERATE(as<std::size_t>(), 1, 2, 5, 8, 21);
	const auto extents = half_spectrum_extents(rank, extent);
	const auto plan = make_plan();
	const auto values = make_values(count_elements(extents));
	const average_kernel<double> kernel({{ make_core(extents) }}, 1);

	std::vector<double> average(extent / 2 + 1, -1.0);
	kernel(plan, loop_schedule(), average.data(), values.data());

	const auto expected = average_reference(values, extents, extent);
	for (std::size_t shell = 0; shell < expected.size(); ++shell)
	{
		INFO( "rank " << rank << ", extent " << extent << ", shell " << shell );
		CHECK_THAT( average[shell], WithinRel(expected[shell], 1e-13) );
	}
}

TEST_CASE(
	"half_spectrum_radial_average_kernel should average what its tally "
	"takes of the elements, of a type other than the averages",
	"[half_spectrum_radial_average_kernel]"
)
{
	const auto rank = GENERATE(as<std::size_t>(), 2, 3);
	const auto extent = GENERATE(as<std::size_t>(), 1, 2, 5, 8, 21);
	const auto extents = half_spectrum_extents(rank, extent);
	const auto plan = make_plan();
	const auto parts = make_values(2 * count_elements(extents));
	std::vector<std::complex<double>> values;
	std::vector<double> powers;
	for (std::size_t i = 0; i < parts.size(); i += 2)
	{
		values.emplace_back(parts[i], -parts[i + 1]);
		powers.push_back(parts[i] * parts[i] + parts[i + 1] * parts[i + 1]);
	}
	const half_spectrum_radial_average_kernel<
		half_spectrum_power_tally, double, std::complex<double>
	> kernel({{ make_core(extents) }}, 1);

	std::vector<double> power(extent / 2 + 1, -1.0);
	kernel(plan, loop_schedule(), power.data(), values.data());

	const auto expected = average_reference(powers, extents, extent);
	for (std::size_t shell = 0; shell < expected.size(); ++shell)
	{
		INFO( "rank " << rank << ", extent " << extent << ", shell " << shell );
		CHECK_THAT( power[shell], WithinRel(expected[shell], 1e-13) );
	}
}

TEST_CASE(
	"half_spectrum_radial_average_kernel should take the elements of two "
	"half spectra of their own strides together, and finish each shell as "
	"its tally does",
	"[half_spectrum_radial_average_kernel]"
)
{
	const auto extent = GENERATE(as<std::size_t>(), 1, 2, 5, 8, 21);
	const auto extents = half_spectrum_extents(2, extent);
	const auto count = count_elements(extents);
	const auto columns = extents[1];
	const auto plan = make_plan();
	const auto first = pair_values(make_values(2 * count));
	auto second = first;
	for (std::size_t i = 0; i < count; ++i)
	{
		second[i] = first[(i + 3) % count] - std::complex<double>(8.0, -8.0);
	}

	// The second half spectrum lies with its axes exchanged.
	std::vector<std::complex<double>> exchanged(count);
	std::vector<double> cross_powers(count);
	std::vector<double> first_powers(count);
	std::vector<double> second_powers(count);
	for (std::size_t i = 0; i < count; ++i)
	{
		exchanged[i % columns * extent + i / columns] = second[i];
		cross_powers[i] = first[i].real() * second[i].real() +
			first[i].imag() * second[i].imag();
		first_powers[i] = std::norm(first[i]);
		second_powers[i] = std::norm(second[i]);
	}
	const operand_core exchanged_core(
		2,
		{{ extent, columns, 0 }},
		{{ 1, static_cast<std::ptrdiff_t>(extent), 0 }}
	);
	const correlation_kernel<double> kernel(
		{{ make_core(extents), exchanged_core }}, 1
	);

	std::vector<double> correlation(columns, -9.0);
	kernel(
		plan,
		loop_schedule(),
		correlation.data(),
		first.data(),
		exchanged.data()
	);

	const auto cross = average_reference(cross_powers, extents, extent);
	const auto left = average_reference(first_powers, extents, extent);
	const auto right = average_reference(second_powers, extents, extent);
	for (std::size_t shell = 0; shell < columns; ++shell)
	{
		INFO( "extent " << extent << ", shell " << shell );
		const auto expected =
			cross[shell] / std::sqrt(left[shell] * right[shell]);
		CHECK_THAT( correlation[shell], WithinAbs(expected, 1e-13) );
	}
}

TEST_CASE(
	"half_spectrum_radial_average_kernel should give the value of a "
	"constant half spectrum to every shell",
	"[half_spectrum_radial_average_kernel]"
)
{
	const auto rank = GENERATE(as<std::size_t>(), 2, 3);
	const auto extents = half_spectrum_extents(rank, 12);
	const auto plan = make_plan();
	const std::vector<float> values(count_elements(extents), 2.5F);
	const average_kernel<float> kernel({{ make_core(extents) }}, 1);

	std::vector<float> average(7, -1.0F);
	kernel(plan, loop_schedule(), average.data(), values.data());

	for (const auto mean : average)
	{
		CHECK( mean == 2.5F );
	}
}

TEST_CASE(
	"half_spectrum_radial_average_kernel should read a strided half "
	"spectrum and write strided averages",
	"[half_spectrum_radial_average_kernel]"
)
{
	const std::size_t extent = 6;
	const std::vector<std::size_t> extents = { 6, 6, 4 };
	const auto plan = make_plan();
	const auto values = make_values(6 * 6 * 4);

	// Every element twice as far apart along x, and a gap after every row.
	const std::array<std::ptrdiff_t, 3> strides = {{ 6 * 11, 11, 2 }};
	std::vector<double> spread(6 * 6 * 11, -100.0);
	for (std::size_t position = 0; position < values.size(); ++position)
	{
		const auto indices = unravel(position, extents);
		spread[
			indices[0] * 66 + indices[1] * 11 + indices[2] * 2
		] = values[position];
	}
	const average_kernel<double> kernel(
		{{ operand_core(3, {{ 6, 6, 4 }}, strides) }}, 3
	);

	std::vector<double> average(4 * 3, -1.0);
	kernel(plan, loop_schedule(), average.data(), spread.data());

	const auto expected = average_reference(values, extents, extent);
	for (std::size_t shell = 0; shell < expected.size(); ++shell)
	{
		CHECK_THAT( average[3 * shell], WithinRel(expected[shell], 1e-13) );
	}
	CHECK( average[1] == -1.0 );
	CHECK( average[2] == -1.0 );
}

TEST_CASE(
	"half_spectrum_radial_average_kernel should cut the rows into about as "
	"many slabs as rows in a slab",
	"[half_spectrum_radial_average_kernel]"
)
{
	using kernel_type = average_kernel<double>;

	CHECK( kernel_type({{ make_core({ 8, 8, 5 }) }}, 1).get_slab_count() == 8 );
	CHECK( kernel_type({{ make_core({ 16, 9 }) }}, 1).get_slab_count() == 4 );
	CHECK( kernel_type({{ make_core({ 10, 6 }) }}, 1).get_slab_count() == 4 );
	CHECK( kernel_type({{ make_core({ 1, 1, 1 }) }}, 1).get_slab_count() == 1 );
}

TEST_CASE(
	"half_spectrum_radial_average_kernel should cost and spread the "
	"elements of the half spectrum",
	"[half_spectrum_radial_average_kernel]"
)
{
	const average_kernel<double> kernel({{ make_core({ 8, 8, 5 }) }}, 1);

	CHECK( kernel.get_element_cost() == 320 );
	CHECK( kernel.get_inner_count() == 320 );
}

TEST_CASE(
	"half_spectrum_radial_average_kernel should give the same bits on any "
	"number of threads",
	"[half_spectrum_radial_average_kernel]"
)
{
	const auto rank = GENERATE(as<std::size_t>(), 2, 3);
	const std::size_t extent = rank == 2 ? 600 : 64;
	const auto extents = half_spectrum_extents(rank, extent);
	const auto plan = make_plan();
	const auto core = make_core(extents);
	const auto values = make_values(count_elements(extents));
	const average_kernel<double> kernel({{ core }}, 1);

	std::vector<double> serial(extent / 2 + 1);
	kernel(plan, loop_schedule(), serial.data(), values.data());

	thread_pool threads(3);
	std::vector<double> threaded(extent / 2 + 1);
	kernel(plan, loop_schedule(threads, 1), threaded.data(), values.data());

	CHECK( threaded == serial );
}

TEST_CASE(
	"half_spectrum_radial_average_kernel should give the same bits of a "
	"correlation on any number of threads",
	"[half_spectrum_radial_average_kernel]"
)
{
	const std::size_t extent = 64;
	const auto extents = half_spectrum_extents(3, extent);
	const auto plan = make_plan();
	const auto core = make_core(extents);
	const auto first = pair_values(make_values(2 * count_elements(extents)));
	auto second = first;
	for (std::size_t i = 0; i < second.size(); ++i)
	{
		second[i] = first[second.size() - 1 - i];
	}
	const correlation_kernel<double> kernel({{ core, core }}, 1);

	std::vector<double> serial(extent / 2 + 1);
	kernel(plan, loop_schedule(), serial.data(), first.data(), second.data());

	const auto thread_count = GENERATE(as<std::size_t>(), 2, 3, 7);
	thread_pool threads(thread_count);
	std::vector<double> threaded(extent / 2 + 1);
	kernel(
		plan,
		loop_schedule(threads, 1),
		threaded.data(),
		first.data(),
		second.data()
	);

	CHECK( threaded == serial );
}
