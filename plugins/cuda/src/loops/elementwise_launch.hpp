// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// Device code: included by `.cu` files only.

#include "flat_layout.hpp"
#include "launch_geometry.hpp"

#include "../hardware/error.hpp"

#include <array>
#include <cstddef>
#include <cstdint>

#include <cuda_runtime.h>

namespace rexlib
{
namespace cuda
{

/// The size in bytes of the parameters every architecture lets a kernel
/// take.
constexpr std::size_t max_kernel_parameter_size = 4096;

/**
 * @brief Get the index of the first element a thread takes in a grid-stride
 * loop.
 *
 * @return std::uint64_t The index.
 */
__device__ inline std::uint64_t get_grid_stride_start() noexcept
{
	return std::uint64_t(blockIdx.x) * blockDim.x + threadIdx.x;
}

/**
 * @brief Get how many elements apart a thread's elements are in a
 * grid-stride loop.
 *
 * @return std::uint64_t The number of threads of the grid.
 */
__device__ inline std::uint64_t get_grid_stride() noexcept
{
	return std::uint64_t(gridDim.x) * blockDim.x;
}

/**
 * @brief Run a functor over the elements of a layout of at most one axis.
 *
 * @tparam Functor Called with the offsets in bytes of the element of every
 * operand, as a `std::array<std::int64_t, Operands>`.
 * @tparam Operands Number of operands.
 * @param functor The functor.
 * @param layout The layout. Its rank is zero or one.
 */
template <typename Functor, std::size_t Operands>
__global__ void linear_kernel(Functor functor, flat_layout<Operands> layout)
{
	const auto count = layout.get_element_count();
	std::array<std::int64_t, Operands> strides = {};
	if (layout.get_rank() != 0)
	{
		for (std::size_t operand = 0; operand < Operands; ++operand)
		{
			strides[operand] = layout.get_stride(operand, 0);
		}
	}

	const auto stride = get_grid_stride();
	for (auto index = get_grid_stride_start(); index < count; index += stride)
	{
		std::array<std::int64_t, Operands> offsets;
		for (std::size_t operand = 0; operand < Operands; ++operand)
		{
			offsets[operand] = layout.get_offset(operand) +
				static_cast<std::int64_t>(index) * strides[operand];
		}

		functor(offsets);
	}
}

/**
 * @brief Run a functor over the elements of a layout of any rank.
 *
 * The linear index of each element is decomposed innermost axis first.
 *
 * @tparam Functor Called with the offsets in bytes of the element of every
 * operand, as a `std::array<std::int64_t, Operands>`.
 * @tparam Operands Number of operands.
 * @param functor The functor.
 * @param layout The layout.
 */
template <typename Functor, std::size_t Operands>
__global__ void strided_kernel(Functor functor, flat_layout<Operands> layout)
{
	const auto count = layout.get_element_count();
	const auto rank = layout.get_rank();
	const auto stride = get_grid_stride();
	for (auto index = get_grid_stride_start(); index < count; index += stride)
	{
		std::array<std::int64_t, Operands> offsets;
		for (std::size_t operand = 0; operand < Operands; ++operand)
		{
			offsets[operand] = layout.get_offset(operand);
		}

		auto remainder = index;
		for (std::size_t axis = 0; axis < rank; ++axis)
		{
			const auto extent = layout.get_extent(axis);
			const auto position = static_cast<std::int64_t>(remainder % extent);
			remainder /= extent;
			for (std::size_t operand = 0; operand < Operands; ++operand)
			{
				offsets[operand] += position * layout.get_stride(operand, axis);
			}
		}

		functor(offsets);
	}
}

/**
 * @brief Launch a functor over the elements of a layout.
 *
 * Takes the linear path when the layout has at most one axis, and the strided
 * one otherwise. Launches nothing for an empty grid.
 *
 * @tparam Functor Called on the device with the offsets in bytes of the
 * element of every operand, as a `std::array<std::int64_t, Operands>`.
 * @tparam Operands Number of operands.
 * @param stream The stream the work is issued on.
 * @param geometry The geometry of the launch, sized for the elements of
 * @p layout.
 * @param layout The layout.
 * @param functor The functor.
 *
 * @throws error If the launch fails.
 */
template <typename Functor, std::size_t Operands>
void launch_elementwise(
	cudaStream_t stream,
	const launch_geometry &geometry,
	const flat_layout<Operands> &layout,
	const Functor &functor
)
{
	static_assert(
		sizeof(Functor) + sizeof(flat_layout<Operands>) <=
			max_kernel_parameter_size,
		"The parameters of the kernel are larger than a kernel can take."
	);

	if (geometry.grid_size == 0)
	{
		return;
	}

	if (layout.get_rank() <= 1)
	{
		linear_kernel<<<geometry.grid_size, geometry.block_size, 0, stream>>>(
			functor,
			layout
		);
	}
	else
	{
		strided_kernel<<<geometry.grid_size, geometry.block_size, 0, stream>>>(
			functor,
			layout
		);
	}
	REXLIB_CUDA_CHECK( cudaGetLastError() );
}

} // namespace cuda
} // namespace rexlib
