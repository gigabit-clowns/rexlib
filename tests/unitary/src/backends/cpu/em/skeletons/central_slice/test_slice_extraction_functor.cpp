// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/em/skeletons/central_slice/slice_extraction_functor.hpp>

#include <backends/cpu/em/skeletons/central_slice/prepared_slice_volumes.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_extraction_kernel_factory.hpp> // editorconfig-checker-disable-line
#include <core/ndarray/content_stamp_source.hpp>

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/hardware/content_stamp.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/em/ops/projection/extract_slices_operation.hpp>

#include "../../../hardware/mock/serial_pool.hpp"
#include "fixtures/slice_extraction_cases.hpp"

#include <complex>
#include <cstddef>
#include <memory>
#include <tuple>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;
using namespace rexlib::test;

namespace
{

using complex_type = std::complex<double>;

const std::size_t slice_extent = 6;
const std::size_t slice_half = slice_extent / 2 + 1;

/**
 * @brief The functor of a slice from a volume of the same extent, sharing
 * @p volumes.
 */
slice_extraction_functor<double> make_functor(
	std::shared_ptr<prepared_slice_volumes<double>> volumes
)
{
	auto plan = make_extraction_plan(slice_extent, slice_extent);
	const std::vector<std::size_t> volume_extents = {
		slice_extent, slice_extent, slice_half
	};
	auto kernel = slice_extraction_kernel_factory()(
		em::extract_slices_operation(slice_extent, em::gridding_window::linear()),
		type_list<complex_type>(),
		type_list<complex_type, double, double>(),
		plan
	);
	return slice_extraction_functor<double>(
		std::move(kernel),
		std::move(plan),
		operand_descriptor(
			strided_layout::make_contiguous_layout(make_span(volume_extents)),
			numerical_type::complex_float64
		),
		std::move(volumes)
	);
}

/**
 * @brief Extract the slice of the identity, with the volume under
 * @p stamp.
 */
std::vector<complex_type> extract(
	const slice_extraction_functor<double> &functor,
	const std::vector<complex_type> &volume,
	content_stamp stamp
)
{
	const std::vector<double> transform = {
		1, 0, 0, 0,
		0, 1, 0, 0,
		0, 0, 1, 0
	};
	const std::vector<double> radial_weights(slice_half, 1.0);
	const std::vector<content_stamp> stamps = {
		stamp, content_stamp(), content_stamp()
	};
	std::vector<complex_type> slice(slice_extent * slice_half);
	functor(
		std::make_tuple(slice.data()),
		std::make_tuple(
			volume.data(), transform.data(), radial_weights.data()
		),
		std::tuple<>(),
		make_span(stamps),
		*get_serial_pool()
	);
	return slice;
}

} // anonymous namespace

TEST_CASE(
	"slice_extraction_functor should extract from the volume, preparing it "
	"once while it holds what it held",
	"[slice_extraction_functor]"
)
{
	auto volume = make_half_spectrum(slice_extent, 5);
	content_stamp_source stamps(true);
	const auto volumes = std::make_shared<prepared_slice_volumes<double>>();
	const auto functor = make_functor(volumes);

	const auto first = extract(functor, volume, stamps.get());
	const auto second = extract(functor, volume, stamps.get());
	CHECK( volumes->get_fill_count() == 1 );
	CHECK( first == second );
	for (std::size_t row = 0; row < 2; ++row)
	for (std::size_t column = 0; column < 2; ++column)
	{
		INFO( "element (" << row << ", " << column << ")" );
		CHECK(
			std::abs(
				first[row * slice_half + column] -
				volume[voxel_position(slice_extent, 0, row, column)]
			) <= 1e-12
		);
	}

	volume[voxel_position(slice_extent, 0, 1, 1)] = complex_type(30, 40);
	stamps.renew();
	const auto written = extract(functor, volume, stamps.get());
	CHECK( volumes->get_fill_count() == 2 );
	CHECK( std::abs(written[slice_half + 1] - complex_type(30, 40)) <= 1e-12 );
}
