// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/em/skeletons/central_slice/slice_extraction_kernel_factory.hpp> // editorconfig-checker-disable-line

#include <backends/cpu/loops/loop_schedule.hpp>

#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/em/ops/projection/extract_slices_operation.hpp>

#include "fixtures/slice_extraction_cases.hpp"

#include <complex>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;
using namespace rexlib::test;

TEST_CASE(
	"slice_extraction_kernel_factory should make the kernel of the window "
	"of the operation and the cores of the plan",
	"[slice_extraction_kernel_factory]"
)
{
	using complex_type = std::complex<double>;
	const std::size_t n = 6;
	const std::size_t volume_extent = 6;
	const auto h = n / 2 + 1;
	const auto plan = make_extraction_plan(n, volume_extent);
	const slice_extraction_kernel_factory factory{};

	const auto kernel = factory(
		em::extract_slices_operation(n, em::gridding_window::linear()),
		type_list<complex_type>(),
		type_list<complex_type, double, double>(),
		plan
	);

	CHECK( kernel.get_element_cost() == n * h * 8 );
	CHECK( kernel.get_inner_count() == n );

	// With the identity and the extent of the slice, an element reads the
	// voxel of its own frequency on the plane z = 0.
	const auto volume = make_half_spectrum(volume_extent, 3);
	const std::vector<double> transform = {
		1, 0, 0, 0,
		0, 1, 0, 0,
		0, 0, 1, 0
	};
	const std::vector<double> radial_weights(h, 1.0);
	std::vector<complex_type> slice(n * h);
	const auto prepared =
		make_prepared_volume(volume, volume_extent, kernel.get_guard());
	kernel(
		loop_schedule(),
		slice.data(),
		prepared,
		transform.data(),
		radial_weights.data()
	);

	for (std::size_t row = 0; row < 2; ++row)
	for (std::size_t column = 0; column < 2; ++column)
	{
		const auto expected =
			volume[voxel_position(volume_extent, 0, row, column)];
		INFO( "element (" << row << ", " << column << ")" );
		CHECK( std::abs(slice[row * h + column] - expected) <= 1e-12 );
	}
}
