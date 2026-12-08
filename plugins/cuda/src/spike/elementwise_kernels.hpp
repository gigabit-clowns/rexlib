// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// A0 spike, E6 and E8. Device translation units only. The two kernel paths
// of the roadmap's section 4 and a launcher that picks one: every operand
// contiguous or broadcast after coalescing, and the general walk over a
// flattened layout. Written to be measured, not to be kept.

#include "cuda/element_model.hpp"

#include "../hardware/error.hpp"

#include <cstddef>
#include <cstdint>
#include <utility>

#include <cuda_runtime_api.h>

namespace rexlib
{
namespace cuda
{
namespace spike
{

// Educated guesses, for the measurement only.
constexpr int max_rank = 8;
constexpr int max_operands = 4;

// A joint layout flattened for a kernel: the output first, then the inputs,
// strides in elements.
struct flat_layout
{
	std::int32_t rank;
	std::int64_t extents[max_rank];
	std::int64_t strides[max_operands][max_rank];
};

// Per operand, 1 for contiguous and 0 for broadcast.
struct linear_steps
{
	std::int32_t values[max_operands];
};

struct launch_geometry
{
	std::size_t count;
	bool linear;
	linear_steps steps;
	flat_layout layout;
};

using elementwise_launcher = void (*)(
	cudaStream_t stream,
	const launch_geometry &geometry,
	void *result,
	const void *const *inputs
);

template <typename Functor, typename R, typename... Xs, std::size_t... Is>
__device__ inline void apply_linear(
	std::size_t i, const linear_steps &steps, R *result,
	std::index_sequence<Is...>, const Xs *...xs
)
{
	store(
		result + i,
		Functor()(
			load(xs + i * static_cast<std::size_t>(steps.values[Is + 1]))...
		)
	);
}

template <typename Functor, typename R, typename... Xs>
__global__ void linear_kernel(
	std::size_t count, linear_steps steps, R *result, const Xs *...xs
)
{
	const std::size_t i =
		blockIdx.x * static_cast<std::size_t>(blockDim.x) + threadIdx.x;
	if (i < count)
	{
		apply_linear<Functor>(
			i, steps, result, std::index_sequence_for<Xs...>(), xs...
		);
	}
}

template <typename Functor, typename R, typename... Xs, std::size_t... Is>
__device__ inline void apply_strided(
	const std::int64_t *offsets, R *result,
	std::index_sequence<Is...>, const Xs *...xs
)
{
	store(result + offsets[0], Functor()(load(xs + offsets[Is + 1])...));
}

template <typename Functor, typename R, typename... Xs>
__global__ void strided_kernel(
	std::size_t count, flat_layout layout, R *result, const Xs *...xs
)
{
	const std::size_t i =
		blockIdx.x * static_cast<std::size_t>(blockDim.x) + threadIdx.x;
	if (i >= count)
	{
		return;
	}

	std::int64_t offsets[1 + sizeof...(Xs)] = {};
	std::size_t rest = i;
	for (int axis = layout.rank - 1; axis >= 0; --axis)
	{
		const auto extent = static_cast<std::size_t>(layout.extents[axis]);
		const auto index = static_cast<std::int64_t>(rest % extent);
		rest /= extent;
		for (std::size_t operand = 0; operand <= sizeof...(Xs); ++operand)
		{
			offsets[operand] += index * layout.strides[operand][axis];
		}
	}

	apply_strided<Functor>(
		offsets, result, std::index_sequence_for<Xs...>(), xs...
	);
}

template <typename Functor, typename R, typename... Xs, std::size_t... Is>
void launch_elementwise_impl(
	cudaStream_t stream,
	const launch_geometry &geometry,
	void *result,
	const void *const *inputs,
	std::index_sequence<Is...>
)
{
	if (geometry.count == 0)
	{
		return;
	}

	const unsigned block_size = 256;
	const auto blocks = static_cast<unsigned>(
		(geometry.count + block_size - 1) / block_size
	);
	if (geometry.linear)
	{
		linear_kernel<Functor, R, Xs...><<<blocks, block_size, 0, stream>>>(
			geometry.count, geometry.steps, static_cast<R*>(result),
			static_cast<const Xs*>(inputs[Is])...
		);
	}
	else
	{
		strided_kernel<Functor, R, Xs...><<<blocks, block_size, 0, stream>>>(
			geometry.count, geometry.layout, static_cast<R*>(result),
			static_cast<const Xs*>(inputs[Is])...
		);
	}
	REXLIB_CUDA_CHECK( cudaGetLastError() );
}

template <typename Functor, typename R, typename... Xs>
void launch_elementwise(
	cudaStream_t stream,
	const launch_geometry &geometry,
	void *result,
	const void *const *inputs
)
{
	launch_elementwise_impl<Functor, R, Xs...>(
		stream, geometry, result, inputs, std::index_sequence_for<Xs...>()
	);
}

// The sixteen element types as a kernel sees them, in the order of
// numerical_type.
#define REXLIB_CUDA_SPIKE_TYPES(X) \
	X(bool) X(char) X(std::int8_t) X(std::uint8_t) X(std::int16_t) \
	X(std::uint16_t) X(std::int32_t) X(std::uint32_t) X(std::int64_t) \
	X(std::uint64_t) X(half_bits) X(float) X(double) \
	X(complex_half_bits) X(device_complex<float>) X(device_complex<double>)

#define REXLIB_CUDA_SPIKE_INEXACT_TYPES(X) \
	X(half_bits) X(float) X(double) \
	X(complex_half_bits) X(device_complex<float>) X(device_complex<double>)

#define REXLIB_CUDA_SPIKE_REAL_TYPES(X) \
	X(char) X(std::int8_t) X(std::uint8_t) X(std::int16_t) \
	X(std::uint16_t) X(std::int32_t) X(std::uint32_t) X(std::int64_t) \
	X(std::uint64_t) X(half_bits) X(float) X(double)

} // namespace spike
} // namespace cuda
} // namespace rexlib
