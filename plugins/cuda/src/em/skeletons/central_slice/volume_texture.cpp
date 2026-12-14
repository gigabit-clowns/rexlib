// SPDX-License-Identifier: GPL-3.0-only

#include "volume_texture.hpp"

#include "../../../hardware/device_guard.hpp"
#include "../../../hardware/error.hpp"

#include <cstring>
#include <stdexcept>
#include <utility>

#include <cuda_runtime.h>

namespace rexlib
{
namespace cuda
{

namespace
{

cudaTextureObject_t make_texture(
	cudaArray_t array,
	cudaTextureFilterMode filter
)
{
	cudaResourceDesc resource;
	std::memset(&resource, 0, sizeof(resource));
	resource.resType = cudaResourceTypeArray;
	resource.res.array.array = array;

	cudaTextureDesc texture;
	std::memset(&texture, 0, sizeof(texture));
	for (auto &mode : texture.addressMode)
	{
		mode = cudaAddressModeBorder;
	}
	texture.filterMode = filter;
	texture.readMode = cudaReadModeElementType;
	texture.normalizedCoords = 0;

	cudaTextureObject_t result = 0;
	REXLIB_CUDA_CHECK(
		cudaCreateTextureObject(&result, &resource, &texture, nullptr)
	);
	return result;
}

} // anonymous namespace

volume_texture::volume_texture(
	int ordinal,
	std::size_t extent,
	numerical_type type
)
	: m_ordinal(ordinal)
	, m_array(nullptr)
	, m_surface(0)
	, m_point(0)
	, m_linear(0)
{
	cudaChannelFormatDesc format;
	if (type == numerical_type::complex_float32)
	{
		format = cudaCreateChannelDesc<float2>();
	}
	else if (type == numerical_type::complex_float64)
	{
		format = cudaCreateChannelDesc<int4>();
	}
	else
	{
		throw std::invalid_argument(
			"volume_texture: The type is not complex_float32 or "
			"complex_float64."
		);
	}

	const auto shape = get_shape(extent);
	const device_guard guard(ordinal);
	REXLIB_CUDA_CHECK_ALLOCATION(
		cudaMalloc3DArray(
			&m_array,
			&format,
			make_cudaExtent(shape[0], shape[1], shape[2]),
			cudaArraySurfaceLoadStore
		)
	);

	try
	{
		cudaResourceDesc resource;
		std::memset(&resource, 0, sizeof(resource));
		resource.resType = cudaResourceTypeArray;
		resource.res.array.array = m_array;
		REXLIB_CUDA_CHECK( cudaCreateSurfaceObject(&m_surface, &resource) );

		m_point = make_texture(m_array, cudaFilterModePoint);
		if (type == numerical_type::complex_float32)
		{
			m_linear = make_texture(m_array, cudaFilterModeLinear);
		}
	}
	catch (...)
	{
		release();
		throw;
	}
}

volume_texture::volume_texture(volume_texture &&other) noexcept
	: m_ordinal(other.m_ordinal)
	, m_array(std::exchange(other.m_array, nullptr))
	, m_surface(std::exchange(other.m_surface, 0))
	, m_point(std::exchange(other.m_point, 0))
	, m_linear(std::exchange(other.m_linear, 0))
{
}

volume_texture::~volume_texture()
{
	release();
}

volume_texture& volume_texture::operator=(volume_texture &&other) noexcept
{
	if (this != &other)
	{
		release();
		m_ordinal = other.m_ordinal;
		m_array = std::exchange(other.m_array, nullptr);
		m_surface = std::exchange(other.m_surface, 0);
		m_point = std::exchange(other.m_point, 0);
		m_linear = std::exchange(other.m_linear, 0);
	}
	return *this;
}

std::array<std::size_t, 3> volume_texture::get_shape(
	std::size_t extent
) noexcept
{
	const auto half = extent / 2;
	return {{ half + 1 + guard_planes, 2 * half + 1, 2 * half + 1 }};
}

cudaArray_t volume_texture::get_array() const noexcept
{
	return m_array;
}

cudaSurfaceObject_t volume_texture::get_surface() const noexcept
{
	return m_surface;
}

cudaTextureObject_t volume_texture::get_point_texture() const noexcept
{
	return m_point;
}

cudaTextureObject_t volume_texture::get_linear_texture() const noexcept
{
	return m_linear;
}

void volume_texture::release() noexcept
{
	if (m_array == nullptr)
	{
		return;
	}

	const device_guard guard(m_ordinal);
	if (m_linear != 0)
	{
		REXLIB_CUDA_CHECK_NO_THROW( cudaDestroyTextureObject(m_linear) );
	}
	if (m_point != 0)
	{
		REXLIB_CUDA_CHECK_NO_THROW( cudaDestroyTextureObject(m_point) );
	}
	if (m_surface != 0)
	{
		REXLIB_CUDA_CHECK_NO_THROW( cudaDestroySurfaceObject(m_surface) );
	}
	REXLIB_CUDA_CHECK_NO_THROW( cudaFreeArray(m_array) );
	m_array = nullptr;
	m_surface = 0;
	m_point = 0;
	m_linear = 0;
}

} // namespace cuda
} // namespace rexlib
