// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/em/skeletons/central_slice/prepared_slice_volume.hpp>
#include <backends/cpu/loops/loop_schedule.hpp>

#include <rexlib/core/dispatch/batched_core_layout_plan.hpp>
#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/layout/core_frame.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/meta/index_array.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/operation/shape_rule/core_input_indices.hpp>
#include <rexlib/core/operation/shape_rule/shape_rule_descriptor_of.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/em/ops/projection/extract_slices_operation.hpp>

#include <boost/math/constants/constants.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <random>
#include <vector>

namespace rexlib
{
namespace test
{

/**
 * @brief The index of a signed frequency on an axis of @p extent samples.
 */
inline
std::size_t stored_index_of(std::ptrdiff_t frequency, std::size_t extent)
{
	return static_cast<std::size_t>(
		frequency < 0
			? frequency + static_cast<std::ptrdiff_t>(extent)
			: frequency
	);
}

/**
 * @brief The position of the voxel (z, y, x) in the contiguous half
 * spectrum of a volume of @p extent samples along each axis.
 */
inline
std::size_t voxel_position(
	std::size_t extent,
	std::size_t z,
	std::size_t y,
	std::size_t x
)
{
	return (z * extent + y) * (extent / 2 + 1) + x;
}

/**
 * @brief A half spectrum of random complex values, for a volume of
 * @p extent samples along each axis.
 */
inline
std::vector<std::complex<double>> make_half_spectrum(
	std::size_t extent,
	unsigned seed
)
{
	std::mt19937 engine(seed);
	std::uniform_real_distribution<double> unit(-1.0, 1.0);
	std::vector<std::complex<double>> result(
		extent * extent * (extent / 2 + 1)
	);
	for (auto &value : result)
	{
		const auto real = unit(engine);
		value = std::complex<double>(real, unit(engine));
	}
	return result;
}

/**
 * @brief The voxel at the signed frequency @p g of the full spectrum a
 * half spectrum stands for, times exp(2 pi i g . C / N).
 *
 * A voxel with a negative x frequency is the conjugate of the stored voxel
 * at -g, unless its x frequency is minus half an even @p extent, which is
 * stored where half the extent is.
 *
 * @param volume The contiguous half spectrum of a volume of @p extent
 * samples along each axis.
 * @param g The frequency (x, y, z), each at most @p extent / 2 in
 * magnitude.
 */
inline
std::complex<double> centred_voxel(
	const std::vector<std::complex<double>> &volume,
	std::size_t extent,
	const std::array<std::ptrdiff_t, 3> &g
)
{
	const auto read = [&] (
		std::ptrdiff_t x,
		std::ptrdiff_t y,
		std::ptrdiff_t z
	)
	{
		return volume[
			voxel_position(
				extent,
				stored_index_of(z, extent),
				stored_index_of(y, extent),
				static_cast<std::size_t>(x)
			)
		];
	};

	const auto stored_x =
		static_cast<std::ptrdiff_t>(stored_index_of(g[0], extent));
	const auto voxel =
		stored_x <= static_cast<std::ptrdiff_t>(extent / 2)
			? read(stored_x, g[1], g[2])
			: std::conj(read(-g[0], -g[1], -g[2]));
	const auto angle =
		2 * boost::math::constants::pi<double>() *
		static_cast<double>(g[0] + g[1] + g[2]) *
		static_cast<double>(extent / 2) / static_cast<double>(extent);
	return voxel * std::complex<double>(std::cos(angle), std::sin(angle));
}

/**
 * @brief The sum of the voxels around a frequency with the weights of the
 * trilinear window, over the full spectrum a half spectrum stands for.
 *
 * @param volume The contiguous half spectrum of a volume of @p extent
 * samples along each axis.
 * @param target The frequency (x, y, z) of the sample.
 */
inline
std::complex<double> reference_trilinear_sample(
	const std::vector<std::complex<double>> &volume,
	std::size_t extent,
	const std::array<double, 3> &target
)
{
	const auto half = static_cast<std::ptrdiff_t>(extent / 2);
	std::complex<double> sum;
	for (std::ptrdiff_t tap = 0; tap < 8; ++tap)
	{
		std::array<std::ptrdiff_t, 3> g;
		double weight = 1.0;
		bool inside = true;
		for (std::size_t axis = 0; axis < 3; ++axis)
		{
			g[axis] =
				static_cast<std::ptrdiff_t>(std::floor(target[axis])) +
				((tap >> axis) & 1);
			const auto distance =
				std::abs(static_cast<double>(g[axis]) - target[axis]);
			weight *= std::max(0.0, 1.0 - distance);
			inside = inside && std::abs(g[axis]) <= half;
		}
		if (inside)
		{
			sum += weight * centred_voxel(volume, extent, g);
		}
	}
	return sum;
}

/**
 * @brief The prepared form of a contiguous half spectrum of a volume of
 * @p extent samples along each axis.
 *
 * @param guard The number of guard planes of the form.
 */
inline
cpu::prepared_slice_volume<double> make_prepared_volume(
	const std::vector<std::complex<double>> &volume,
	std::size_t extent,
	std::size_t guard
)
{
	const auto h = static_cast<std::ptrdiff_t>(extent / 2 + 1);
	cpu::prepared_slice_volume<double> result(extent, guard);
	result.fill(
		volume.data(),
		{{ static_cast<std::ptrdiff_t>(extent) * h, h, 1 }},
		cpu::loop_schedule()
	);
	return result;
}

/**
 * @brief Plan the extraction of one slice from one volume, with contiguous
 * operands that have no batch axes.
 *
 * @param slice_extent The extent n of the slice.
 * @param volume_extent The extent N of the volume.
 */
inline
batched_core_layout_plan make_extraction_plan(
	std::size_t slice_extent,
	std::size_t volume_extent
)
{
	using shape_rule_type = em::extract_slices_operation::shape_rule_type;

	const std::vector<std::size_t> slice_extents = {
		slice_extent, slice_extent / 2 + 1
	};
	const std::vector<std::size_t> volume_extents = {
		volume_extent, volume_extent, volume_extent / 2 + 1
	};
	const std::vector<std::size_t> transform_extents = { 3, 4 };
	const std::vector<std::size_t> radial_extents = { slice_extent / 2 + 1 };
	const auto describe = [] (
		const std::vector<std::size_t> &extents,
		numerical_type data_type
	)
	{
		return operand_descriptor(
			strided_layout::make_contiguous_layout(make_span(extents)),
			data_type,
			nullptr
		);
	};

	const std::array<std::size_t, 2> axes = {{ 0, 1 }};
	const auto core_inputs =
		make_index_array(typename core_input_indices<shape_rule_type>::type());
	const std::array<operand_descriptor, 1> outputs = {{
		describe(slice_extents, numerical_type::complex_float64)
	}};
	const std::array<operand_descriptor, 3> inputs = {{
		describe(volume_extents, numerical_type::complex_float64),
		describe(transform_extents, numerical_type::float64),
		describe(radial_extents, numerical_type::float64)
	}};

	return batched_core_layout_plan(
		core_frame(slice_extents, make_span(axes)),
		make_span(outputs),
		make_span(inputs),
		shape_rule_descriptor_of<shape_rule_type>::get().get_input_cores(),
		shape_rule_descriptor_of<shape_rule_type>::get().get_placement(),
		make_span(core_inputs.data(), core_inputs.size()),
		batched_core_indexing::none
	);
}

} // namespace test
} // namespace rexlib
