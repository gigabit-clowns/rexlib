// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <em/skeletons/half_spectrum_radial/half_spectrum_radial_average_launcher.hpp> // editorconfig-checker-disable-line
#include <em/skeletons/half_spectrum_radial/half_spectrum_radial_average_plan.hpp> // editorconfig-checker-disable-line
#include <em/skeletons/half_spectrum_radial/half_spectrum_radial_average_program_builder.hpp> // editorconfig-checker-disable-line

#include <hardware/device_memory_resource.hpp>

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/em/ops/spectrum/half_spectrum_radial_average_2d_operation.hpp>
#include <rexlib/em/ops/spectrum/half_spectrum_radial_average_3d_operation.hpp>
#include <rexlib/em/ops/spectrum/half_spectrum_radial_correlation_3d_operation.hpp> // editorconfig-checker-disable-line

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <vector>

using namespace rexlib;

namespace
{

/// No launchers: the plan is made without them.
template <std::size_t Inputs>
struct no_launchers
{
	using table_type =
		cuda::half_spectrum_radial_average_launch_table<Inputs>;

	static const table_type& get() noexcept
	{
		static const table_type table = {};
		return table;
	}
};

/// No limit on the scratch.
constexpr std::size_t unlimited = std::numeric_limits<std::size_t>::max();

operand_descriptor make_operand(
	const std::vector<std::size_t> &extents,
	const memory_resource &resource
)
{
	return operand_descriptor(
		strided_layout::make_contiguous_layout(make_span(extents)),
		numerical_type::float32,
		&resource
	);
}

/// Plan the average of a batch of contiguous half spectra of float32.
template <typename Op>
cuda::half_spectrum_radial_average_plan<1> plan_average(
	const std::vector<std::size_t> &batch,
	std::size_t extent,
	std::size_t rank,
	std::size_t scratch_limit
)
{
	const cuda::device_memory_resource memory(0);
	auto averages = batch;
	averages.push_back(extent / 2 + 1);
	auto spectra = batch;
	for (std::size_t axis = 0; axis + 1 < rank; ++axis)
	{
		spectra.push_back(extent);
	}
	spectra.push_back(extent / 2 + 1);
	const std::array<operand_descriptor, 1> outputs = {{
		make_operand(averages, memory)
	}};
	const std::array<operand_descriptor, 1> inputs = {{
		make_operand(spectra, memory)
	}};

	const cuda::half_spectrum_radial_average_program_builder<
		Op,
		no_launchers<1>
	> builder;
	return cuda::half_spectrum_radial_average_plan<1>(
		builder.make_plan(Op(), make_span(outputs), make_span(inputs)),
		sizeof(cuda::half_spectrum_shell_partial<double>),
		scratch_limit
	);
}

cuda::half_spectrum_radial_average_plan<1> plan_images(
	const std::vector<std::size_t> &batch,
	std::size_t extent,
	std::size_t scratch_limit = unlimited
)
{
	return plan_average<em::half_spectrum_radial_average_2d_operation>(
		batch,
		extent,
		2,
		scratch_limit
	);
}

cuda::half_spectrum_radial_average_plan<1> plan_volumes(
	const std::vector<std::size_t> &batch,
	std::size_t extent,
	std::size_t scratch_limit = unlimited
)
{
	return plan_average<em::half_spectrum_radial_average_3d_operation>(
		batch,
		extent,
		3,
		scratch_limit
	);
}

} // anonymous namespace

TEST_CASE(
	"a half_spectrum_radial_average_plan should hand the kernels the "
	"frequencies, the slabs and the strides in bytes",
	"[half_spectrum_radial_average_plan]"
)
{
	const auto images = plan_images({ 3 }, 8);
	const auto &image = images.get_geometry();
	CHECK( image.frequencies.get_extent() == 8 );
	CHECK( image.frequencies.get_shell_count() == 5 );
	// 8 rows: slabs of 3.
	CHECK( image.slabs.get_rows_per_slab() == 3 );
	CHECK( image.slabs.get_slab_count() == 3 );
	CHECK( image.spectrum_strides[0][0] == 20 );
	CHECK( image.spectrum_strides[0][1] == 4 );
	CHECK( image.average_stride == 4 );

	const auto volumes = plan_volumes({ 2 }, 9);
	const auto &volume = volumes.get_geometry();
	CHECK( volume.frequencies.get_extent() == 9 );
	// 81 rows: slabs of 9, a plane each.
	CHECK( volume.slabs.get_rows_per_slab() == 9 );
	CHECK( volume.slabs.get_slab_count() == 9 );
	CHECK( volume.spectrum_strides[0][0] == 180 );
	CHECK( volume.spectrum_strides[0][1] == 20 );
	CHECK( volume.spectrum_strides[0][2] == 4 );
}

TEST_CASE(
	"a half_spectrum_radial_average_plan should take the batch elements in "
	"groups whose sums fit the scratch",
	"[half_spectrum_radial_average_plan]"
)
{
	// Images of 8: 3 slabs of 5 shells, 240 bytes each.
	const auto whole = plan_images({ 10 }, 8);
	CHECK( whole.get_group_size() == 10 );
	CHECK( whole.get_scratch_size() == 2400 );

	const auto groups = plan_images({ 10 }, 8, 1000);
	CHECK( groups.get_group_size() == 4 );
	CHECK( groups.get_scratch_size() == 960 );

	const auto single = plan_images({ 10 }, 8, 10);
	CHECK( single.get_group_size() == 1 );
	CHECK( single.get_scratch_size() == 240 );

	const auto empty = plan_images({ 0 }, 8);
	CHECK( empty.get_group_size() == 0 );
	CHECK( empty.get_scratch_size() == 0 );

	// A volume of 64: 64 slabs of 33 shells, 33792 bytes.
	const auto volume = plan_volumes({}, 64);
	CHECK( volume.get_group_size() == 1 );
	CHECK( volume.get_scratch_size() == 33792 );
}

TEST_CASE(
	"a half_spectrum_radial_average_plan should hand the kernels the strides "
	"of each half spectrum",
	"[half_spectrum_radial_average_plan]"
)
{
	using operation_type = em::half_spectrum_radial_correlation_3d_operation;
	const cuda::device_memory_resource memory(0);
	const std::vector<std::size_t> batched = { 3, 8, 8, 5 };
	const std::vector<std::size_t> reversed = { 5, 8, 8 };
	const std::array<operand_descriptor, 1> outputs = {{
		make_operand({ 3, 5 }, memory)
	}};

	// The second half spectrum has no batch axis and its axes lie in the
	// opposite order.
	const std::array<operand_descriptor, 2> inputs = {{
		operand_descriptor(
			strided_layout::make_contiguous_layout(make_span(batched)),
			numerical_type::complex_float32,
			&memory
		),
		operand_descriptor(
			strided_layout::make_contiguous_layout(make_span(reversed))
				.transpose(),
			numerical_type::complex_float32,
			&memory
		)
	}};
	const cuda::half_spectrum_radial_average_program_builder<
		operation_type,
		no_launchers<2>
	> builder;

	// The three sums of a shell and its count.
	const cuda::half_spectrum_radial_average_plan<2> plan(
		builder.make_plan(
			operation_type(), make_span(outputs), make_span(inputs)
		),
		32,
		unlimited
	);

	using stride_list = std::array<std::int64_t, 3>;
	const auto &geometry = plan.get_geometry();
	CHECK( geometry.frequencies.get_extent() == 8 );
	CHECK( geometry.slabs.get_slab_count() == 8 );
	CHECK( geometry.spectrum_strides[0] == stride_list{{ 320, 40, 8 }} );
	CHECK( geometry.spectrum_strides[1] == stride_list{{ 8, 64, 512 }} );
	CHECK( geometry.average_stride == 4 );

	const auto &layout = plan.get_batched_core_plan().get_layout();
	const auto flat = layout.make_flat_layout<3>(0);
	REQUIRE( flat.get_rank() == 1 );
	CHECK( flat.get_extent(0) == 3 );
	CHECK( flat.get_stride(0, 0) == 20 );
	CHECK( flat.get_stride(1, 0) == 2560 );
	CHECK( flat.get_stride(2, 0) == 0 );

	// 3 volumes of 8 slabs of 5 shells.
	CHECK( plan.get_group_size() == 3 );
	CHECK( plan.get_scratch_size() == 3840 );
}
