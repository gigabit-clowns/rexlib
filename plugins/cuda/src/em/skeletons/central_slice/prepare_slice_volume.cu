// SPDX-License-Identifier: GPL-3.0-only

#include "prepare_slice_volume.hpp"
#include "volume_texture.hpp"

#include "../../../hardware/device_profile.hpp"
#include "../../../hardware/error.hpp"
#include "../../../config.hpp"

#include <rexlib/backends/portable/em/programs/projection/stored_voxel.hpp> // editorconfig-checker-disable-line

#include <cmath>
#include <cstdint>
#include <stdexcept>

#include <cuda_runtime.h>

namespace rexlib
{
namespace cuda
{

namespace
{

__device__ inline void write_element(
	cudaSurfaceObject_t surface,
	float real,
	float imaginary,
	int x,
	int y,
	int z
) noexcept
{
	surf3Dwrite(
		make_float2(real, imaginary),
		surface,
		x * static_cast<int>(sizeof(float2)),
		y,
		z
	);
}

__device__ inline void write_element(
	cudaSurfaceObject_t surface,
	double real,
	double imaginary,
	int x,
	int y,
	int z
) noexcept
{
	// The halves of each part, low first, as they lie in memory.
	surf3Dwrite(
		make_int4(
			__double2loint(real),
			__double2hiint(real),
			__double2loint(imaginary),
			__double2hiint(imaginary)
		),
		surface,
		x * static_cast<int>(sizeof(int4)),
		y,
		z
	);
}

/// Writes one element of the prepared form a thread.
template <typename Real>
__global__ void prepare_slice_volume_kernel(
	cudaSurfaceObject_t surface,
	const char *volume,
	device_core core,
	std::int32_t extent,
	const double *phases,
	std::uint32_t width,
	std::uint32_t height,
	std::uint32_t count
)
{
	const auto half = extent / 2;
	const auto guard = static_cast<std::int32_t>(volume_texture::guard_planes);
	const auto index = blockIdx.x * blockDim.x + threadIdx.x;
	if (index < count)
	{
		const auto x = static_cast<std::int32_t>(index % width);
		const auto rest = index / width;
		const auto y = static_cast<std::int32_t>(rest % height);
		const auto z = static_cast<std::int32_t>(rest / height);
		const auto g_x = x - guard;
		const auto g_y = y - half;
		const auto g_z = z - half;

		Real real(0);
		Real imaginary(0);
		const auto voxel = portable::find_stored_voxel(extent, g_x, g_y, g_z);
		if (voxel.present)
		{
			const auto *element = reinterpret_cast<const Real*>(
				volume +
				static_cast<std::int64_t>(voxel.z) * core.get_stride(0) +
				static_cast<std::int64_t>(voxel.y) * core.get_stride(1) +
				static_cast<std::int64_t>(voxel.x) * core.get_stride(2)
			);
			const auto stored_real = element[0];
			const auto stored_imaginary = voxel.conjugated
				? -element[1]
				: element[1];

			const auto sum = g_x + g_y + g_z;
			if (extent % 2 == 0)
			{
				const auto sign = (sum & 1) != 0 ? Real(-1) : Real(1);
				real = sign * stored_real;
				imaginary = sign * stored_imaginary;
			}
			else
			{
				auto m = (sum * half) % extent;
				m = m < 0 ? m + extent : m;
				const auto factor_real = static_cast<Real>(phases[2 * m]);
				const auto factor_imaginary =
					static_cast<Real>(phases[2 * m + 1]);
				real = stored_real * factor_real -
					stored_imaginary * factor_imaginary;
				imaginary = stored_real * factor_imaginary +
					stored_imaginary * factor_real;
			}
		}

		write_element(surface, real, imaginary, x, y, z);
	}
}

template <typename Real>
void launch(
	cudaStream_t stream,
	const device_profile &profile,
	cudaSurfaceObject_t surface,
	const void *volume,
	const device_core &core,
	const double *phases
)
{
	const auto extent = static_cast<std::size_t>(core.get_extent(0));
	const auto shape = volume_texture::get_shape(extent);
	const auto count =
		static_cast<std::uint64_t>(shape[0]) * shape[1] * shape[2];
	if (count >= (std::uint64_t(1) << 32))
	{
		throw std::invalid_argument(
			"prepare_slice_volume: The prepared form has 2^32 elements or "
			"more."
		);
	}
	// A thread an element, every block issued at once: a grid that loops,
	// sized by make_launch_geometry, asks for more blocks than a
	// multiprocessor of sm_86 holds, and the last ones then run their share
	// of the volume nearly alone, at a third of the bandwidth.
	const std::uint64_t block_size = REXLIB_CUDA_BLOCK_SIZE;
	const auto grid_size = (count + block_size - 1) / block_size;
	if (grid_size == 0)
	{
		return;
	}
	if (grid_size > profile.get_max_grid_size())
	{
		throw std::invalid_argument(
			"prepare_slice_volume: The prepared form needs more blocks than "
			"the device takes in a grid."
		);
	}

	prepare_slice_volume_kernel<Real>
		<<<
			static_cast<unsigned>(grid_size),
			static_cast<unsigned>(block_size),
			0,
			stream
		>>>(
			surface,
			static_cast<const char*>(volume),
			core,
			static_cast<std::int32_t>(extent),
			phases,
			static_cast<std::uint32_t>(shape[0]),
			static_cast<std::uint32_t>(shape[1]),
			static_cast<std::uint32_t>(count)
		);
	REXLIB_CUDA_CHECK( cudaGetLastError() );
}

} // anonymous namespace

void prepare_slice_volume(
	cudaStream_t stream,
	const device_profile &profile,
	cudaSurfaceObject_t surface,
	const void *volume,
	const device_core &core,
	numerical_type type,
	const double *phases
)
{
	switch (type)
	{
	case numerical_type::complex_float32:
		launch<float>(stream, profile, surface, volume, core, phases);
		break;
	case numerical_type::complex_float64:
		launch<double>(stream, profile, surface, volume, core, phases);
		break;
	default:
		throw std::invalid_argument(
			"prepare_slice_volume: The type is not complex_float32 or "
			"complex_float64."
		);
	}
}

std::vector<double> make_slice_volume_phases(std::size_t extent)
{
	constexpr double two_pi = 6.283185307179586476925286766559;

	std::vector<double> result(2 * extent);
	const auto n = static_cast<double>(extent);
	for (std::size_t m = 0; m < extent; ++m)
	{
		// The turns, in [-1/2, 1/2), so that the angle is reduced before it
		// rounds.
		auto turns = static_cast<double>(m) / n;
		if (turns >= 0.5)
		{
			turns -= 1.0;
		}
		const auto angle = two_pi * turns;
		result[2 * m] = std::cos(angle);
		result[2 * m + 1] = std::sin(angle);
	}
	return result;
}

} // namespace cuda
} // namespace rexlib
