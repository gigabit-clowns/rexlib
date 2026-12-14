// SPDX-License-Identifier: GPL-3.0-only

#include "coarse_weight_probe.hpp"
#include "volume_texture.hpp"

#include "../../../hardware/device_guard.hpp"
#include "../../../hardware/error.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>

#include <cmath>
#include <cstring>

#include <cuda_runtime.h>

namespace rexlib
{
namespace cuda
{

namespace
{

/// Fractions of a voxel along each axis the probe reads at.
constexpr int lattice = 513;

/// The threads of a block of the probe.
constexpr unsigned block_size = 256;

/// The voxel of the delta along each axis; the 8 cells around it are those
/// from 0 to 2.
constexpr int delta = 1;

/// The volume of extent 2, (9, 3, 3), all 0 but the delta, which is 1 in
/// its real part and -1 in its imaginary part.
__global__ void fill_probe_kernel(
	cudaSurfaceObject_t surface,
	int width,
	int height,
	int depth
)
{
	const auto index = static_cast<int>(blockIdx.x * blockDim.x + threadIdx.x);
	if (index < width * height * depth)
	{
		const auto x = index % width;
		const auto y = (index / width) % height;
		const auto z = index / (width * height);
		const auto is_delta = x == delta && y == delta && z == delta;
		surf3Dwrite(
			is_delta ? make_float2(1.0F, -1.0F) : make_float2(0.0F, 0.0F),
			surface,
			x * static_cast<int>(sizeof(float2)),
			y,
			z
		);
	}
}

/// The weight of the delta, exactly, at a fraction of a cell: f in the
/// cell below it, 1 - f in the one above.
__device__ inline double get_exact_weight(int cell, float fraction) noexcept
{
	const auto f = static_cast<double>(fraction);
	return cell == 0 ? f : 1.0 - f;
}

/// The largest difference between a weight the texture applies to the
/// delta and the exact one, for one point of the lattice in each of the 8
/// cells, into the bits of a non-negative float.
__global__ void probe_kernel(
	cudaTextureObject_t texture,
	unsigned *largest_error
)
{
	const auto index = blockIdx.x * blockDim.x + threadIdx.x;
	const auto count = static_cast<unsigned>(lattice * lattice * lattice);
	float largest = 0.0F;
	if (index < count)
	{
		const auto i = static_cast<int>(index % lattice);
		const auto j = static_cast<int>((index / lattice) % lattice);
		const auto k = static_cast<int>(index / (lattice * lattice));
		const float fraction[3] = {
			static_cast<float>(i) / static_cast<float>(lattice),
			static_cast<float>(j) / static_cast<float>(lattice),
			static_cast<float>(k) / static_cast<float>(lattice)
		};
		for (int cell = 0; cell < 8; ++cell)
		{
			const int corner[3] = {
				cell & 1,
				(cell >> 1) & 1,
				(cell >> 2) & 1
			};
			// The texel of voxel v is centred on v + 1/2.
			const auto value = tex3D<float2>(
				texture,
				static_cast<float>(delta - 1 + corner[0]) + fraction[0] + 0.5F,
				static_cast<float>(delta - 1 + corner[1]) + fraction[1] + 0.5F,
				static_cast<float>(delta - 1 + corner[2]) + fraction[2] + 0.5F
			);
			const auto exact =
				get_exact_weight(corner[0], fraction[0]) *
				get_exact_weight(corner[1], fraction[1]) *
				get_exact_weight(corner[2], fraction[2]);
			const auto error = static_cast<float>(
				fmax(
					fabs(static_cast<double>(value.x) - exact),
					fabs(static_cast<double>(value.y) + exact)
				)
			);
			// A NaN counts as the largest error there is.
			largest = error <= largest ? largest : (
				isnan(error) ? INFINITY : error
			);
		}
	}

	// The bits of non-negative floats order as the floats do.
	atomicMax(largest_error, __float_as_uint(largest));
}

/// A stream of the probe's own, destroyed after waiting for it.
class probe_stream
{
public:
	probe_stream()
	{
		REXLIB_CUDA_CHECK(
			cudaStreamCreateWithFlags(&m_stream, cudaStreamNonBlocking)
		);
	}

	probe_stream(const probe_stream&) = delete;
	probe_stream& operator=(const probe_stream&) = delete;

	~probe_stream()
	{
		REXLIB_CUDA_CHECK_NO_THROW( cudaStreamSynchronize(m_stream) );
		REXLIB_CUDA_CHECK_NO_THROW( cudaStreamDestroy(m_stream) );
	}

	cudaStream_t get() const noexcept
	{
		return m_stream;
	}

private:
	cudaStream_t m_stream = nullptr;
};

/// The word on the device the probe reduces into.
class probe_word
{
public:
	probe_word()
	{
		REXLIB_CUDA_CHECK_ALLOCATION( cudaMalloc(&m_word, sizeof(unsigned)) );
	}

	probe_word(const probe_word&) = delete;
	probe_word& operator=(const probe_word&) = delete;

	~probe_word()
	{
		REXLIB_CUDA_CHECK_NO_THROW( cudaFree(m_word) );
	}

	unsigned* get() const noexcept
	{
		return m_word;
	}

private:
	unsigned *m_word = nullptr;
};

} // anonymous namespace

coarse_weight_probe probe_coarse_weights(int ordinal)
{
	const device_guard guard(ordinal);
	// The stream is destroyed first, after waiting for the kernels that
	// read the texture and write the word.
	const volume_texture volume(ordinal, 2, numerical_type::complex_float32);
	const probe_word word;
	const probe_stream stream;

	const auto shape = volume_texture::get_shape(2);
	const auto elements = static_cast<unsigned>(shape[0] * shape[1] * shape[2]);
	fill_probe_kernel<<<
		(elements + block_size - 1) / block_size,
		block_size,
		0,
		stream.get()
	>>>(
		volume.get_surface(),
		static_cast<int>(shape[0]),
		static_cast<int>(shape[1]),
		static_cast<int>(shape[2])
	);
	REXLIB_CUDA_CHECK( cudaGetLastError() );

	REXLIB_CUDA_CHECK(
		cudaMemsetAsync(word.get(), 0, sizeof(unsigned), stream.get())
	);
	const auto points = static_cast<unsigned>(lattice * lattice * lattice);
	probe_kernel<<<
		(points + block_size - 1) / block_size,
		block_size,
		0,
		stream.get()
	>>>(volume.get_linear_texture(), word.get());
	REXLIB_CUDA_CHECK( cudaGetLastError() );

	unsigned bits = 0;
	REXLIB_CUDA_CHECK(
		cudaMemcpyAsync(
			&bits,
			word.get(),
			sizeof(unsigned),
			cudaMemcpyDeviceToHost,
			stream.get()
		)
	);
	REXLIB_CUDA_CHECK( cudaStreamSynchronize(stream.get()) );

	float largest = 0.0F;
	static_assert(sizeof(largest) == sizeof(bits), "float is 32 bits");
	std::memcpy(&largest, &bits, sizeof(bits));
	const auto error = static_cast<double>(largest);
	return coarse_weight_probe{ error, error <= coarse_weight_limit };
}

} // namespace cuda
} // namespace rexlib
