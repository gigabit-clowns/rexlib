// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <em/skeletons/central_slice/prepare_slice_volume.hpp>
#include <em/skeletons/central_slice/volume_texture.hpp>
#include <hardware/device_profile.hpp>
#include <hardware/error.hpp>

#include <rexlib/backends/portable/em/programs/projection/stored_voxel.hpp> // editorconfig-checker-disable-line

#include "../../../hardware/test_driver.hpp"

#include <cmath>
#include <complex>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

#include <cuda_runtime.h>

using namespace rexlib;

namespace
{

/// Device memory of a test, freed with the object.
class device_memory
{
public:
	explicit device_memory(std::size_t size)
	{
		REXLIB_CUDA_CHECK( cudaMalloc(&m_data, size) );
	}

	device_memory(const device_memory &other) = delete;

	~device_memory()
	{
		cudaFree(m_data);
	}

	device_memory& operator=(const device_memory &other) = delete;

	void* get() const noexcept
	{
		return m_data;
	}

private:
	void *m_data = nullptr;
};

/// The prepared form of a volume, as the contract defines it.
template <typename Real>
std::complex<long double> expected_element(
	const std::vector<std::complex<Real>> &volume,
	std::int64_t extent,
	std::int64_t x_stride,
	std::int32_t g_x,
	std::int32_t g_y,
	std::int32_t g_z
)
{
	const auto n = static_cast<std::int32_t>(extent);
	const auto voxel = portable::find_stored_voxel(n, g_x, g_y, g_z);
	if (!voxel.present)
	{
		return 0;
	}

	const auto h = extent / 2 + 1;
	const auto index = (voxel.z * extent + voxel.y) * h * x_stride +
		voxel.x * x_stride;
	auto value = std::complex<long double>(
		volume[static_cast<std::size_t>(index)].real(),
		volume[static_cast<std::size_t>(index)].imag()
	);
	if (voxel.conjugated)
	{
		value = std::conj(value);
	}

	if (extent % 2 == 0)
	{
		// exp(pi i (g_x + g_y + g_z)), exactly.
		return (g_x + g_y + g_z) % 2 == 0 ? value : -value;
	}

	const auto centre = static_cast<long double>(extent / 2);
	const auto turns = static_cast<long double>(g_x + g_y + g_z) * centre /
		static_cast<long double>(extent);
	const auto angle = 2.0L * 3.141592653589793238462643383279502884L *
		(turns - std::round(turns));
	return value * std::complex<long double>(std::cos(angle), std::sin(angle));
}

template <typename Real>
void check_prepared(std::size_t extent, numerical_type type, Real tolerance)
{
	// The volume's x stride is two elements, so that the core's strides are
	// not those of a dense volume.
	const std::int64_t x_stride = 2;
	const auto h = extent / 2 + 1;
	const auto count = extent * extent * h * x_stride;
	std::vector<std::complex<Real>> volume(count);
	for (std::size_t i = 0; i < count; ++i)
	{
		volume[i] = std::complex<Real>(
			static_cast<Real>(1 + i % 97) / Real(8),
			-static_cast<Real>(1 + i % 89) / Real(16)
		);
	}
	const auto element_size =
		static_cast<std::int64_t>(sizeof(std::complex<Real>));
	cuda::device_core core;
	core.set_rank(3);
	core.set_axis(
		0,
		static_cast<std::int64_t>(extent),
		static_cast<std::int64_t>(extent * h) * x_stride * element_size
	);
	core.set_axis(
		1,
		static_cast<std::int64_t>(extent),
		static_cast<std::int64_t>(h) * x_stride * element_size
	);
	core.set_axis(2, static_cast<std::int64_t>(h), x_stride * element_size);

	const device_memory device_volume(count * sizeof(std::complex<Real>));
	REXLIB_CUDA_CHECK(
		cudaMemcpy(
			device_volume.get(),
			volume.data(),
			count * sizeof(std::complex<Real>),
			cudaMemcpyHostToDevice
		)
	);
	const auto phases = cuda::make_slice_volume_phases(extent);
	const device_memory device_phases(phases.size() * sizeof(double));
	REXLIB_CUDA_CHECK(
		cudaMemcpy(
			device_phases.get(),
			phases.data(),
			phases.size() * sizeof(double),
			cudaMemcpyHostToDevice
		)
	);

	const cuda::volume_texture prepared(0, extent, type);
	const cuda::device_profile profile(16, 2147483647U);
	cuda::prepare_slice_volume(
		nullptr,
		profile,
		prepared.get_surface(),
		device_volume.get(),
		core,
		type,
		static_cast<const double*>(device_phases.get())
	);

	const auto shape = cuda::volume_texture::get_shape(extent);
	std::vector<std::complex<Real>> result(shape[0] * shape[1] * shape[2]);
	cudaMemcpy3DParms copy;
	std::memset(&copy, 0, sizeof(copy));
	copy.srcArray = prepared.get_array();
	copy.dstPtr = make_cudaPitchedPtr(
		result.data(),
		shape[0] * sizeof(std::complex<Real>),
		shape[0],
		shape[1]
	);
	copy.extent = make_cudaExtent(shape[0], shape[1], shape[2]);
	copy.kind = cudaMemcpyDeviceToHost;
	REXLIB_CUDA_CHECK( cudaMemcpy3D(&copy) );

	const auto guard = static_cast<std::int32_t>(
		cuda::volume_texture::guard_planes
	);
	const auto half = static_cast<std::int32_t>(extent / 2);
	for (std::size_t z = 0; z < shape[2]; ++z)
	{
		for (std::size_t y = 0; y < shape[1]; ++y)
		{
			for (std::size_t x = 0; x < shape[0]; ++x)
			{
				const auto g_x = static_cast<std::int32_t>(x) - guard;
				const auto g_y = static_cast<std::int32_t>(y) - half;
				const auto g_z = static_cast<std::int32_t>(z) - half;
				const auto expected = expected_element(
					volume,
					static_cast<std::int64_t>(extent),
					x_stride,
					g_x,
					g_y,
					g_z
				);
				const auto &actual = result[(z * shape[1] + y) * shape[0] + x];
				INFO(
					"N " << extent << " g " << g_x << " " << g_y << " " << g_z
				);
				CHECK(
					std::abs(
						std::complex<long double>(
							actual.real(),
							actual.imag()
						) - expected
					) <= tolerance * std::abs(expected)
				);
			}
		}
	}
}

} // anonymous namespace

TEST_CASE(
	"prepare_slice_volume should write each voxel of the full spectrum "
	"times its phase, in complex_float32",
	"[prepare_slice_volume]"
)
{
	if (!cuda::has_test_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const auto extent = GENERATE(as<std::size_t>(), 1, 2, 3, 4, 5, 8, 9, 16);
	// An even extent multiplies by a sign; an odd one rounds the factor and
	// the product.
	check_prepared<float>(
		extent,
		numerical_type::complex_float32,
		extent % 2 == 0 ? 0.0f : 4e-7f
	);
}

TEST_CASE(
	"prepare_slice_volume should write each voxel of the full spectrum "
	"times its phase, in complex_float64",
	"[prepare_slice_volume]"
)
{
	if (!cuda::has_test_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const auto extent = GENERATE(as<std::size_t>(), 1, 2, 3, 4, 5, 8, 9, 16);
	check_prepared<double>(
		extent,
		numerical_type::complex_float64,
		extent % 2 == 0 ? 0.0 : 8e-16
	);
}

TEST_CASE(
	"make_slice_volume_phases should give exp(2 pi i m / N), reduced before "
	"it rounds",
	"[prepare_slice_volume]"
)
{
	const auto phases = cuda::make_slice_volume_phases(5);

	REQUIRE( phases.size() == 10 );
	CHECK( phases[0] == 1.0 );
	CHECK( phases[1] == 0.0 );
	for (std::size_t m = 1; m < 5; ++m)
	{
		const auto angle = 2.0L * 3.141592653589793238462643383279502884L *
			static_cast<long double>(m) / 5.0L;
		CHECK( std::abs(phases[2 * m] - std::cos(angle)) <= 4.5e-16L );
		CHECK( std::abs(phases[2 * m + 1] - std::sin(angle)) <= 4.5e-16L );
	}
}
