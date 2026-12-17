// SPDX-License-Identifier: GPL-3.0-only

#include "coarse_weight_probe.hpp"

#include <boost/container_hash/hash.hpp>

namespace rexlib
{
namespace cuda
{

coarse_weight_probe_key::coarse_weight_probe_key(int ordinal) noexcept
	: m_ordinal(ordinal)
{
}

std::size_t coarse_weight_probe_key::hash() const noexcept
{
	std::size_t seed = 0;
	boost::hash_combine(seed, m_ordinal);
	return seed;
}

bool coarse_weight_probe_key::equals(
	const program_cache_key &other
) const noexcept
{
	// The cache compares only keys of the same type.
	return m_ordinal ==
		static_cast<const coarse_weight_probe_key&>(other).m_ordinal;
}

std::shared_ptr<const coarse_weight_probe> find_coarse_weight_probe(
	program_cache *cache,
	int ordinal
)
{
	if (cache != nullptr)
	{
		if (const auto found = cache->touch(coarse_weight_probe_key(ordinal)))
		{
			return std::static_pointer_cast<const coarse_weight_probe>(found);
		}
	}

	auto result =
		std::make_shared<coarse_weight_probe>(probe_coarse_weights(ordinal));
	if (cache != nullptr)
	{
		cache->store(
			std::make_unique<coarse_weight_probe_key>(ordinal),
			result
		);
	}
	return result;
}

bool can_use_coarse_weights(
	em::weight_precision precision,
	em::gridding_profile profile,
	numerical_type real_type,
	program_cache *cache,
	int ordinal
)
{
	return precision == em::weight_precision::coarse &&
		profile == em::gridding_profile::triangle &&
		real_type == numerical_type::float32 &&
		find_coarse_weight_probe(cache, ordinal)->passes;
}

} // namespace cuda
} // namespace rexlib
