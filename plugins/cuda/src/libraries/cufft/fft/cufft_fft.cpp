// SPDX-License-Identifier: GPL-3.0-only

#include "cufft_fft.hpp"

#include "cufft_plan.hpp"
#include "cufft_plan_key.hpp"

#include <rexlib/core/dispatch/program_cache.hpp>

#include <memory>
#include <utility>

namespace rexlib
{
namespace cuda
{

namespace
{

/**
 * @brief Get the plan of a batch from the cache, making and keeping it when
 * missing.
 *
 * Two builders that miss at once each make one, and the cache keeps either.
 */
std::shared_ptr<const cufft_plan> find_plan(
	const fourier_transform_geometry &geometry,
	numerical_type complex_type,
	int ordinal,
	program_cache *cache
)
{
	if (cache == nullptr)
	{
		return std::make_shared<cufft_plan>(geometry, complex_type, ordinal);
	}

	const cufft_plan_key key(ordinal, complex_type, geometry);
	if (const auto found = cache->touch(key))
	{
		return std::static_pointer_cast<const cufft_plan>(found);
	}

	auto result = std::make_shared<cufft_plan>(geometry, complex_type, ordinal);
	cache->store(
		std::make_unique<cufft_plan_key>(ordinal, complex_type, geometry),
		result
	);
	return result;
}

} // anonymous namespace

cufft_fft::cufft_fft(
	const fourier_transform_geometry &geometry,
	numerical_type complex_type,
	int ordinal,
	program_cache *cache
)
	: m_plan(find_plan(geometry, complex_type, ordinal, cache))
{
}

std::size_t cufft_fft::get_work_size() const noexcept
{
	return m_plan->get_work_size();
}

void cufft_fft::transform(
	ops::fourier_direction direction,
	void *output,
	const void *input,
	void *work_area,
	cudaStream_t stream
) const
{
	m_plan->execute(direction, output, input, work_area, stream);
}

} // namespace cuda
} // namespace rexlib
