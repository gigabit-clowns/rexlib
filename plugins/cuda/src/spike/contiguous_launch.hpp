// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// A0 spike, E5. Device translation units only: the launcher a table entry
// names, and the element types a kernel sees for each numerical_type.

#include "cuda/element_model.hpp"
#include "launch_table.hpp"

#include "../hardware/error.hpp"

#include <cstdint>

namespace rexlib
{
namespace cuda
{
namespace spike
{

template <typename Functor, typename T>
void launch_contiguous(
	cudaStream_t stream,
	std::size_t count,
	void *result,
	const void *x,
	const void *y
)
{
	if (count == 0)
	{
		return;
	}

	const unsigned block_size = 256;
	const auto blocks =
		static_cast<unsigned>((count + block_size - 1) / block_size);
	contiguous_kernel<Functor, T, T, T><<<blocks, block_size, 0, stream>>>(
		count,
		static_cast<T*>(result),
		static_cast<const T*>(x),
		static_cast<const T*>(y)
	);
	REXLIB_CUDA_CHECK( cudaGetLastError() );
}

// The table of a functor over every element type, in the order of
// numerical_type.
#define REXLIB_CUDA_SPIKE_LAUNCH_TABLE(functor) \
	{{ \
		&launch_contiguous<functor, bool>, \
		&launch_contiguous<functor, char>, \
		&launch_contiguous<functor, std::int8_t>, \
		&launch_contiguous<functor, std::uint8_t>, \
		&launch_contiguous<functor, std::int16_t>, \
		&launch_contiguous<functor, std::uint16_t>, \
		&launch_contiguous<functor, std::int32_t>, \
		&launch_contiguous<functor, std::uint32_t>, \
		&launch_contiguous<functor, std::int64_t>, \
		&launch_contiguous<functor, std::uint64_t>, \
		&launch_contiguous<functor, half_bits>, \
		&launch_contiguous<functor, float>, \
		&launch_contiguous<functor, double>, \
		&launch_contiguous<functor, complex_half_bits>, \
		&launch_contiguous<functor, device_complex<float>>, \
		&launch_contiguous<functor, device_complex<double>> \
	}}

} // namespace spike
} // namespace cuda
} // namespace rexlib
