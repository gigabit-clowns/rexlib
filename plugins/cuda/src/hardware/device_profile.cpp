// SPDX-License-Identifier: GPL-3.0-only

#include "device_profile.hpp"

#include "error.hpp"

#include <cuda_runtime.h>

namespace rexlib
{
namespace cuda
{

namespace
{

unsigned query_attribute(cudaDeviceAttr attribute, int ordinal)
{
	int result = 0;
	REXLIB_CUDA_CHECK( cudaDeviceGetAttribute(&result, attribute, ordinal) );
	return static_cast<unsigned>(result);
}

} // anonymous namespace

device_profile::device_profile(
	unsigned multiprocessor_count,
	unsigned max_grid_size
) noexcept
	: m_multiprocessor_count(multiprocessor_count)
	, m_max_grid_size(max_grid_size)
{
}

unsigned device_profile::get_multiprocessor_count() const noexcept
{
	return m_multiprocessor_count;
}

unsigned device_profile::get_max_grid_size() const noexcept
{
	return m_max_grid_size;
}

device_profile device_profile::query(int ordinal)
{
	return device_profile(
		query_attribute(cudaDevAttrMultiProcessorCount, ordinal),
		query_attribute(cudaDevAttrMaxGridDimX, ordinal)
	);
}

} // namespace cuda
} // namespace rexlib
