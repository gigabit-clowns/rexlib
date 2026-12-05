// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <backends/cpu/em/skeletons/central_slice/row_insertion_kernel.hpp>

#include <backends/cpu/em/skeletons/central_slice/alternating_sign.hpp>
#include <backends/cpu/em/programs/reconstruction/insert_slices/unit_weight.hpp>
#include <backends/cpu/em/parameters/gridding_window/triangle_window.hpp>

#include <complex>
#include <limits>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;
using Catch::Matchers::WithinAbs;

namespace
{

using kernel_type = row_insertion_kernel<
	double,
	triangle_window,
	alternating_sign<double>,
	unit_weight
>;
using complex_type = std::complex<double>;

const std::size_t extent = 8;
const std::size_t half = extent / 2 + 1;

// The contiguous core of an (8, 8, 5) half spectrum.
const operand_core volume_core(
	3,
	{ extent, extent, half },
	{ static_cast<std::ptrdiff_t>(extent * half), half, 1 }
);

std::size_t index(std::size_t z, std::size_t y, std::size_t x)
{
	return (z * extent + y) * half + x;
}

} // anonymous namespace

TEST_CASE(
	"row_insertion_kernel should spread one sample over the eight voxels "
	"around it, within the box and the stored half",
	"[row_insertion_kernel]"
)
{
	const triangle_window window;
	const alternating_sign<double> phase;
	kernel_type kernel(window, phase, extent, volume_core, volume_core);

	std::vector<complex_type> numerator(extent * extent * half);
	std::vector<double> denominator(numerator.size());
	kernel.bind(numerator.data(), denominator.data());

	// One sample, k = 0, landing on (1.25, 2.5, -0.75), with value 2.
	const std::vector<complex_type> samples = { complex_type(2, 0) };
	const std::vector<complex_type> phases = { complex_type(1, 0) };
	const std::vector<double> radial = { 1.0 };
	const virtual_row<double> row(
		false,
		0,
		0.0,
		{{ 1.25, 2.5, -0.75 }},
		{{ 0, 0, 0 }},
		samples.data(),
		1,
		phases.data(),
		complex_type(1, 0),
		radial.data(),
		1,
		0,
		1.0
	);
	const unit_weight::slice_state<double> state;

	// The footprint spans z = -1 and z = 0, in two boxes.
	for (const auto &z : {
		frequency_interval(-4, -1),
		frequency_interval(0, 3)
	})
	{
		kernel.set_box(z, frequency_interval(0, 4), frequency_interval(0, 4));
		kernel.insert(row, state, 0, 1);
	}

	// z = -1 is stored at 7, z = 0 at 0; y = 2 and 3; x = 1 and 2.
	CHECK_THAT(
		denominator[index(7, 2, 1)],
		WithinAbs(0.75 * 0.5 * 0.75, 1e-12)
	);
	CHECK_THAT(
		denominator[index(0, 3, 2)],
		WithinAbs(0.25 * 0.5 * 0.25, 1e-12)
	);
	CHECK_THAT(
		numerator[index(7, 2, 1)].real(),
		WithinAbs(2 * 0.75 * 0.5 * 0.75, 1e-12)
	);
	// (x + y + z) = 1 + 2 + 7 is even, so the sign is positive there, and
	// odd at (2, 3, 0).
	CHECK_THAT( numerator[index(2, 3, 0)].real(), WithinAbs(0.0, 1e-12) );
	CHECK_THAT(
		numerator[index(0, 3, 2)].real(),
		WithinAbs(-2 * 0.25 * 0.5 * 0.25, 1e-12)
	);

	double total = 0.0;
	for (const auto weight : denominator)
	{
		total += weight;
	}
	CHECK_THAT( total, WithinAbs(1.0, 1e-12) );
}

TEST_CASE(
	"row_insertion_kernel should write nothing outside its box or below x = 0",
	"[row_insertion_kernel]"
)
{
	const triangle_window window;
	const alternating_sign<double> phase;
	kernel_type kernel(window, phase, extent, volume_core, volume_core);

	std::vector<complex_type> numerator(extent * extent * half);
	std::vector<double> denominator(numerator.size());
	kernel.bind(numerator.data(), denominator.data());
	kernel.set_box(
		frequency_interval(0, 4),
		frequency_interval(0, 4),
		frequency_interval(0, 4)
	);

	// Straddles x = 0 and z = 0.
	const std::vector<complex_type> samples = { complex_type(1, 0) };
	const std::vector<complex_type> phases = { complex_type(1, 0) };
	const std::vector<double> radial = { 1.0 };
	const virtual_row<double> row(
		false,
		0,
		0.0,
		{{ -0.5, 1.0, -0.5 }},
		{{ 0, 0, 0 }},
		samples.data(),
		1,
		phases.data(),
		complex_type(1, 0),
		radial.data(),
		1,
		0,
		1.0
	);
	const unit_weight::slice_state<double> state;

	kernel.insert(row, state, 0, 1);

	double total = 0.0;
	for (const auto weight : denominator)
	{
		total += weight;
	}
	// Only x = 0 (weight 1/2) and z = 0 (weight 1/2) of the footprint stay.
	CHECK_THAT( total, WithinAbs(0.25, 1e-12) );
	CHECK_THAT( denominator[index(0, 1, 0)], WithinAbs(0.25, 1e-12) );
}

TEST_CASE(
	"row_insertion_kernel should add the taps at the lowest frequency of an "
	"even extent along x to the voxels of the highest",
	"[row_insertion_kernel]"
)
{
	const triangle_window window;
	const alternating_sign<double> phase;
	kernel_type kernel(window, phase, extent, volume_core, volume_core);

	std::vector<complex_type> numerator(extent * extent * half);
	std::vector<double> denominator(numerator.size());
	kernel.bind(numerator.data(), denominator.data());

	// One sample, k = 0, landing on (-3.75, 1, 2), with value 2 + i.
	const std::vector<complex_type> samples = { complex_type(2, 1) };
	const std::vector<complex_type> phases = { complex_type(1, 0) };
	const std::vector<double> radial = { 1.0 };
	const virtual_row<double> row(
		false,
		0,
		0.0,
		{{ -3.75, 1.0, 2.0 }},
		{{ 0, 0, 0 }},
		samples.data(),
		1,
		phases.data(),
		complex_type(1, 0),
		radial.data(),
		1,
		0,
		1.0
	);
	const unit_weight::slice_state<double> state;

	for (const auto &x : {
		frequency_interval(-4, -4),
		frequency_interval(0, 4)
	})
	{
		kernel.set_box(frequency_interval(0, 4), frequency_interval(0, 4), x);
		kernel.insert(row, state, 0, 1);
	}

	// The tap at x = -4 weighs 3/4 and is stored at x = 4. The one at
	// x = -3 is not stored. (x + y + z) = -4 + 1 + 2 is odd.
	double total = 0.0;
	for (const auto weight : denominator)
	{
		total += weight;
	}
	CHECK_THAT( total, WithinAbs(0.75, 1e-12) );
	CHECK_THAT( denominator[index(2, 1, 4)], WithinAbs(0.75, 1e-12) );
	CHECK_THAT( numerator[index(2, 1, 4)].real(), WithinAbs(-1.5, 1e-12) );
	CHECK_THAT( numerator[index(2, 1, 4)].imag(), WithinAbs(-0.75, 1e-12) );
}

TEST_CASE(
	"row_insertion_kernel should skip a sample beyond the last shell or with "
	"a radial weight of 0",
	"[row_insertion_kernel]"
)
{
	const triangle_window window;
	const alternating_sign<double> phase;
	kernel_type kernel(window, phase, extent, volume_core, volume_core);

	std::vector<complex_type> numerator(extent * extent * half);
	std::vector<double> denominator(numerator.size());
	kernel.bind(numerator.data(), denominator.data());
	kernel.set_box(
		frequency_interval(0, 4),
		frequency_interval(0, 4),
		frequency_interval(0, 4)
	);

	const auto not_a_number = std::numeric_limits<double>::quiet_NaN();
	const std::vector<complex_type> samples = {
		complex_type(1, 0), complex_type(not_a_number, 0), complex_type(1, 0)
	};
	const std::vector<complex_type> phases(3, complex_type(1, 0));
	const std::vector<double> radial = { 1.0, 0.0, 1.0 };
	const virtual_row<double> row(
		false,
		0,
		0.0,
		{{ 1, 1, 1 }},
		{{ 1, 0, 0 }},
		samples.data(),
		1,
		phases.data(),
		complex_type(1, 0),
		radial.data(),
		1,
		1,
		1.0
	);
	const unit_weight::slice_state<double> state;

	kernel.insert(row, state, 0, 3);

	double total = 0.0;
	for (const auto weight : denominator)
	{
		total += weight;
	}
	CHECK_THAT( total, WithinAbs(1.0, 1e-12) );
	for (const auto value : numerator)
	{
		CHECK( value == value );
	}
}

TEST_CASE(
	"row_insertion_kernel should scale what a sample adds by the weight of "
	"its row",
	"[row_insertion_kernel]"
)
{
	const triangle_window window;
	const alternating_sign<double> phase;
	kernel_type kernel(window, phase, extent, volume_core, volume_core);

	std::vector<complex_type> numerator(extent * extent * half);
	std::vector<double> denominator(numerator.size());
	kernel.bind(numerator.data(), denominator.data());
	kernel.set_box(
		frequency_interval(0, 4),
		frequency_interval(0, 4),
		frequency_interval(0, 4)
	);

	// One sample, k = 0, landing on the voxel (2, 2, 2), with value 3.
	const std::vector<complex_type> samples = { complex_type(3, 0) };
	const std::vector<complex_type> phases = { complex_type(1, 0) };
	const std::vector<double> radial = { 0.5 };
	const virtual_row<double> row(
		false,
		0,
		0.0,
		{{ 2, 2, 2 }},
		{{ 0, 0, 0 }},
		samples.data(),
		1,
		phases.data(),
		complex_type(1, 0),
		radial.data(),
		1,
		0,
		-4.0
	);
	const unit_weight::slice_state<double> state;

	kernel.insert(row, state, 0, 1);

	CHECK_THAT( denominator[index(2, 2, 2)], WithinAbs(-2.0, 1e-12) );
	CHECK_THAT( numerator[index(2, 2, 2)].real(), WithinAbs(-6.0, 1e-12) );
}

TEST_CASE(
	"row_insertion_kernel should add nothing for a sample whose radial "
	"weight is 0, whatever the weight of its row",
	"[row_insertion_kernel]"
)
{
	const triangle_window window;
	const alternating_sign<double> phase;
	kernel_type kernel(window, phase, extent, volume_core, volume_core);

	std::vector<complex_type> numerator(extent * extent * half);
	std::vector<double> denominator(numerator.size());
	kernel.bind(numerator.data(), denominator.data());
	kernel.set_box(
		frequency_interval(0, 4),
		frequency_interval(0, 4),
		frequency_interval(0, 4)
	);

	const std::vector<complex_type> samples(2, complex_type(1, 0));
	const std::vector<complex_type> phases(2, complex_type(1, 0));
	const std::vector<double> radial = { 0.0, 0.0 };
	const virtual_row<double> row(
		false,
		0,
		0.0,
		{{ 1, 1, 1 }},
		{{ 1, 0, 0 }},
		samples.data(),
		1,
		phases.data(),
		complex_type(1, 0),
		radial.data(),
		1,
		1,
		std::numeric_limits<double>::quiet_NaN()
	);
	const unit_weight::slice_state<double> state;

	kernel.insert(row, state, 0, 2);

	CHECK( denominator == std::vector<double>(denominator.size()) );
	CHECK( numerator == std::vector<complex_type>(numerator.size()) );
}
