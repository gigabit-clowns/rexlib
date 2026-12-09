// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// A0 spike. The element model of CUDA as E2 tries it: what a kernel sees in
// a buffer of each element type, the type it computes in, and how it loads
// and stores. Device only.
//
// float16_t cannot be named usefully in a kernel: every member of it is
// defined inside librexlib. A kernel sees its 16 bits instead, and the
// launcher casts the pointer. A complex buffer is read as ::cuda::std::complex,
// which has the layout of std::complex.

#include <cuda/std/complex>
#include <cuda_fp16.h>

#include <cstddef>

namespace rexlib
{
namespace cuda
{

// Inside rexlib::cuda the name cuda is this namespace, so CCCL's has to be
// written ::cuda.
template <typename T>
using device_complex = ::cuda::std::complex<T>;

struct half_bits
{
	unsigned short bits;
};

struct complex_half_bits
{
	half_bits real;
	half_bits imag;
};

__device__ inline float half_to_float(half_bits value) noexcept
{
	return __half2float(__ushort_as_half(value.bits));
}

__device__ inline half_bits float_to_half(float value) noexcept
{
	return half_bits{ __half_as_ushort(__float2half(value)) };
}

template <typename T>
__device__ inline T load(const T *ptr) noexcept
{
	return *ptr;
}

__device__ inline float load(const half_bits *ptr) noexcept
{
	return half_to_float(*ptr);
}

__device__ inline device_complex<float> load(
	const complex_half_bits *ptr
) noexcept
{
	return device_complex<float>(
		half_to_float(ptr->real), half_to_float(ptr->imag)
	);
}

template <typename T, typename U>
__device__ inline void store(T *ptr, const U &value) noexcept
{
	*ptr = static_cast<T>(value);
}

__device__ inline void store(half_bits *ptr, float value) noexcept
{
	*ptr = float_to_half(value);
}

__device__ inline void store(
	complex_half_bits *ptr,
	const device_complex<float> &value
) noexcept
{
	*ptr = complex_half_bits{
		float_to_half(value.real()), float_to_half(value.imag())
	};
}

// One thread per element over contiguous operands: the simplest launch,
// enough to try an element model.
template <typename Functor, typename R, typename... Xs>
__global__ void contiguous_kernel(std::size_t count, R *result, const Xs *...xs)
{
	const std::size_t i =
		blockIdx.x * static_cast<std::size_t>(blockDim.x) + threadIdx.x;
	if (i < count)
	{
		store(result + i, Functor()(load(xs + i)...));
	}
}

} // namespace cuda
} // namespace rexlib
