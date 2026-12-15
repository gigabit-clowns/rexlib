// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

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
#include <rexlib/em/ops/spectrum/radial_half_spectrum_2d_operation.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <vector>

using namespace rexlib;

namespace
{

/// No launchers: the plan is made without them.
struct no_launchers
{
	using table_type = cuda::half_spectrum_radial_average_launch_table;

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

/// Plan an operation of contiguous float32 operands of the given extents.
template <typename Op>
cuda::half_spectrum_radial_average_plan plan_operands(
	const Op &operation,
	const std::vector<std::size_t> &output,
	const std::vector<std::size_t> &input
)
{
	const cuda::device_memory_resource memory(0);
	const std::array<operand_descriptor, 1> outputs = {{
		make_operand(output, memory)
	}};
	const std::array<operand_descriptor, 1> inputs = {{
		make_operand(input, memory)
	}};

	const cuda::half_spectrum_radial_average_program_builder<
		Op,
		no_launchers
	> builder;
	return cuda::half_spectrum_radial_average_plan(
		builder.make_plan(operation, make_span(outputs), make_span(inputs)),
		unlimited
	);
}

/// Plan the average of a batch of contiguous half spectra of float32.
template <typename Op>
cuda::half_spectrum_radial_average_plan plan_average(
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
		no_launchers
	> builder;
	return cuda::half_spectrum_radial_average_plan(
		builder.make_plan(Op(), make_span(outputs), make_span(inputs)),
		scratch_limit
	);
}

cuda::half_spectrum_radial_average_plan plan_images(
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

cuda::half_spectrum_radial_average_plan plan_volumes(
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
	CHECK( image.spectrum_strides[0] == 20 );
	CHECK( image.spectrum_strides[1] == 4 );
	CHECK( image.average_stride == 4 );

	const auto volumes = plan_volumes({ 2 }, 9);
	const auto &volume = volumes.get_geometry();
	CHECK( volume.frequencies.get_extent() == 9 );
	// 81 rows: slabs of 9, a plane each.
	CHECK( volume.slabs.get_rows_per_slab() == 9 );
	CHECK( volume.slabs.get_slab_count() == 9 );
	CHECK( volume.spectrum_strides[0] == 180 );
	CHECK( volume.spectrum_strides[1] == 20 );
	CHECK( volume.spectrum_strides[2] == 4 );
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
	"a half_spectrum_radial_average_plan should reject a core that is not "
	"the half spectrum of a signal",
	"[half_spectrum_radial_average_plan]"
)
{
	using Catch::Matchers::ContainsSubstring;
	using em::half_spectrum_radial_average_2d_operation;
	using em::half_spectrum_radial_average_3d_operation;
	const auto images = half_spectrum_radial_average_2d_operation();

	// A profile of one axis in place of the half spectrum.
	CHECK_THROWS_WITH(
		plan_operands(em::radial_half_spectrum_2d_operation(8), { 8, 5 }, { 5 }),
		ContainsSubstring("two or three core axes")
	);
	CHECK_THROWS_WITH(
		plan_operands(images, { 1 }, { 0, 1 }),
		ContainsSubstring("at least one sample")
	);
	CHECK_THROWS_WITH(
		plan_operands(
			half_spectrum_radial_average_3d_operation(),
			{ 5 },
			{ 8, 9, 5 }
		),
		ContainsSubstring("share their extent")
	);
	// A last axis that is not N / 2 + 1, in the spectrum or the averages.
	CHECK_THROWS_WITH(
		plan_operands(images, { 4 }, { 8, 4 }),
		ContainsSubstring("N / 2 + 1")
	);
	CHECK_THROWS_WITH(
		plan_operands(images, { 4 }, { 8, 5 }),
		ContainsSubstring("N / 2 + 1")
	);
	CHECK_NOTHROW(plan_operands(images, { 5 }, { 8, 5 }));
}
