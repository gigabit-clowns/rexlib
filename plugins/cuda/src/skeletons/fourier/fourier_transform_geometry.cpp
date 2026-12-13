// SPDX-License-Identifier: GPL-3.0-only

#include "fourier_transform_geometry.hpp"

#include <boost/container_hash/hash.hpp>

namespace rexlib
{
namespace cuda
{

fourier_side_geometry::fourier_side_geometry(
	const std::array<std::int64_t, 3> &embed,
	std::int64_t stride,
	std::int64_t distance
) noexcept
	: m_embed(embed)
	, m_stride(stride)
	, m_distance(distance)
{
}

const std::array<std::int64_t, 3>&
fourier_side_geometry::get_embed() const noexcept
{
	return m_embed;
}

std::int64_t fourier_side_geometry::get_stride() const noexcept
{
	return m_stride;
}

std::int64_t fourier_side_geometry::get_distance() const noexcept
{
	return m_distance;
}

bool fourier_side_geometry::operator==(
	const fourier_side_geometry &other
) const noexcept
{
	return m_embed == other.m_embed &&
		m_stride == other.m_stride &&
		m_distance == other.m_distance;
}

bool fourier_side_geometry::operator!=(
	const fourier_side_geometry &other
) const noexcept
{
	return !(*this == other);
}

fourier_transform_geometry::fourier_transform_geometry(
	std::size_t rank,
	const std::array<std::int64_t, 3> &extents,
	std::int64_t batch,
	const fourier_side_geometry &input,
	const fourier_side_geometry &output
) noexcept
	: m_rank(rank)
	, m_extents(extents)
	, m_batch(batch)
	, m_input(input)
	, m_output(output)
{
}

std::size_t fourier_transform_geometry::get_rank() const noexcept
{
	return m_rank;
}

const std::array<std::int64_t, 3>&
fourier_transform_geometry::get_extents() const noexcept
{
	return m_extents;
}

std::int64_t fourier_transform_geometry::get_batch() const noexcept
{
	return m_batch;
}

const fourier_side_geometry&
fourier_transform_geometry::get_input() const noexcept
{
	return m_input;
}

const fourier_side_geometry&
fourier_transform_geometry::get_output() const noexcept
{
	return m_output;
}

std::size_t fourier_transform_geometry::hash() const noexcept
{
	std::size_t seed = boost::hash_value(m_rank);
	boost::hash_range(seed, m_extents.begin(), m_extents.end());
	boost::hash_combine(seed, m_batch);
	for (const auto *side : { &m_input, &m_output })
	{
		boost::hash_range(
			seed,
			side->get_embed().begin(),
			side->get_embed().end()
		);
		boost::hash_combine(seed, side->get_stride());
		boost::hash_combine(seed, side->get_distance());
	}
	return seed;
}

bool fourier_transform_geometry::operator==(
	const fourier_transform_geometry &other
) const noexcept
{
	return m_rank == other.m_rank &&
		m_extents == other.m_extents &&
		m_batch == other.m_batch &&
		m_input == other.m_input &&
		m_output == other.m_output;
}

bool fourier_transform_geometry::operator!=(
	const fourier_transform_geometry &other
) const noexcept
{
	return !(*this == other);
}

} // namespace cuda
} // namespace rexlib
