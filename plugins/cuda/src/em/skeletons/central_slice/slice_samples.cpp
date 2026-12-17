// SPDX-License-Identifier: GPL-3.0-only

#include "slice_samples.hpp"

#include <rexlib/backends/portable/em/programs/projection/slice_shell.hpp>
#include <rexlib/backends/portable/em/programs/spectrum/signed_frequency.hpp> // editorconfig-checker-disable-line

#include <boost/container_hash/hash.hpp>

#include <algorithm>
#include <stdexcept>

namespace rexlib
{
namespace cuda
{

namespace
{

/**
 * @brief Call a function with each sample of a slice, by k_y and then by
 * k_x.
 */
template <typename Visit>
void visit_samples(std::size_t extent, Visit &&visit)
{
	const auto n = static_cast<std::int32_t>(extent);
	for (std::int32_t row = 0; row < n; ++row)
	{
		// The stored rows hold the frequencies from 0 up and then the
		// negative ones: from the lowest frequency this is the order of k_y.
		const auto stored = (row + (n + 1) / 2) % n;
		const auto k_y = portable::signed_frequency(stored, n);
		for (std::int32_t k_x = 0; k_x <= n / 2; ++k_x)
		{
			const auto shell = portable::get_slice_shell(n, k_x, k_y);
			if (shell >= 0)
			{
				visit(k_x, k_y, shell);
			}
		}
	}
}

} // anonymous namespace

slice_samples::slice_samples(std::size_t extent)
	: m_shell_ends(extent / 2 + 1, 0)
{
	if (extent > max_extent)
	{
		throw std::invalid_argument(
			"slice_samples: The extent is larger than max_extent."
		);
	}

	m_samples.reserve(count_slice_samples(extent));
	visit_samples(
		extent,
		[this] (std::int32_t k_x, std::int32_t k_y, std::int32_t shell)
		{
			m_samples.push_back({
				static_cast<std::int16_t>(k_x),
				static_cast<std::int16_t>(k_y),
				static_cast<std::uint16_t>(shell),
				static_cast<std::uint16_t>(k_x == 0 ? 1 : 2)
			});
			++m_shell_ends[static_cast<std::size_t>(shell)];
		}
	);

	// The visit is by k_y and then by k_x, which a stable sort keeps within
	// each shell.
	std::stable_sort(
		m_samples.begin(),
		m_samples.end(),
		[] (const slice_sample &left, const slice_sample &right)
		{
			return left.shell < right.shell;
		}
	);
	for (std::size_t shell = 1; shell < m_shell_ends.size(); ++shell)
	{
		m_shell_ends[shell] += m_shell_ends[shell - 1];
	}
}

span<const slice_sample> slice_samples::get_samples() const noexcept
{
	return make_span(m_samples);
}

span<const std::int32_t> slice_samples::get_shell_ends() const noexcept
{
	return make_span(m_shell_ends);
}

std::size_t count_slice_samples(std::size_t extent) noexcept
{
	std::size_t count = 0;
	visit_samples(
		extent,
		[&count] (std::int32_t, std::int32_t, std::int32_t) { ++count; }
	);
	return count;
}

slice_samples_key::slice_samples_key(
	int ordinal,
	std::size_t extent,
	table which
) noexcept
	: m_ordinal(ordinal)
	, m_extent(extent)
	, m_table(which)
{
}

std::size_t slice_samples_key::hash() const noexcept
{
	std::size_t seed = 0;
	boost::hash_combine(seed, m_ordinal);
	boost::hash_combine(seed, m_extent);
	boost::hash_combine(seed, static_cast<int>(m_table));
	return seed;
}

bool slice_samples_key::equals(const program_cache_key &other) const noexcept
{
	// The cache compares only keys of the same type.
	const auto &key = static_cast<const slice_samples_key&>(other);
	return m_ordinal == key.m_ordinal &&
		m_extent == key.m_extent &&
		m_table == key.m_table;
}

} // namespace cuda
} // namespace rexlib
