// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "fourier_transform_kind.hpp"

#include <array>
#include <cstddef>
#include <cstdint>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Where the elements of one side of a batch of transforms are, in the
 * advanced layout of an FFT library.
 *
 * Element `(b, x, y, z)` of a rank 3 transform is at
 * `b * distance + ((x * embed[1] + y) * embed[2] + z) * stride`, and lower
 * ranks drop the leading terms. Counted in elements, never zero or negative.
 * `embed[0]` is the extent of the first axis: the distance stands for it.
 */
class fourier_side_geometry
{
public:
	/**
	 * @brief Describe a side.
	 *
	 * @param embed The extent each axis is embedded in, outermost first.
	 * Entries past the rank are one.
	 * @param stride The distance between two elements of the innermost axis.
	 * @param distance The distance between the first elements of two
	 * transforms of the batch.
	 */
	fourier_side_geometry(
		const std::array<std::int64_t, 3> &embed,
		std::int64_t stride,
		std::int64_t distance
	) noexcept;

	/**
	 * @brief Get the extents the axes are embedded in.
	 *
	 * @return const std::array<std::int64_t, 3>& Outermost first.
	 */
	const std::array<std::int64_t, 3>& get_embed() const noexcept;

	/**
	 * @brief Get the distance between two elements of the innermost axis.
	 *
	 * @return std::int64_t The stride, in elements.
	 */
	std::int64_t get_stride() const noexcept;

	/**
	 * @brief Get the distance between two transforms of the batch.
	 *
	 * @return std::int64_t The distance, in elements.
	 */
	std::int64_t get_distance() const noexcept;

	friend bool operator==(
		const fourier_side_geometry &lhs,
		const fourier_side_geometry &rhs
	) noexcept
	{
		return lhs.m_embed == rhs.m_embed &&
			lhs.m_stride == rhs.m_stride &&
			lhs.m_distance == rhs.m_distance;
	}

	friend bool operator!=(
		const fourier_side_geometry &lhs,
		const fourier_side_geometry &rhs
	) noexcept
	{
		return !(lhs == rhs);
	}

private:
	std::array<std::int64_t, 3> m_embed;
	std::int64_t m_stride;
	std::int64_t m_distance;
};

/**
 * @brief A batch of transforms of one to three axes, in the advanced layout
 * of an FFT library: their kind, their extents, how many, and where each
 * side is.
 *
 * The extents are the signal's. A half spectrum holds `n / 2 + 1` elements
 * along the innermost axis, the one of the last extent, and the embeds of
 * its side are counted in them.
 */
class fourier_transform_geometry
{
public:
	/// The most axes a transform has.
	static constexpr std::size_t max_rank = 3;

	/**
	 * @brief Describe a batch of transforms.
	 *
	 * @param kind The domain of each side.
	 * @param rank The number of transformed axes, from 1 to @ref max_rank.
	 * @param extents The extent of each transformed axis, outermost first.
	 * Entries past @p rank are one.
	 * @param batch The number of transforms. Not zero.
	 * @param input Where the transforms read.
	 * @param output Where the transforms write.
	 */
	fourier_transform_geometry(
		fourier_transform_kind kind,
		std::size_t rank,
		const std::array<std::int64_t, 3> &extents,
		std::int64_t batch,
		const fourier_side_geometry &input,
		const fourier_side_geometry &output
	) noexcept;

	/**
	 * @brief Get the domain of each side.
	 *
	 * @return fourier_transform_kind The kind.
	 */
	fourier_transform_kind get_kind() const noexcept;

	/**
	 * @brief Get the number of transformed axes.
	 *
	 * @return std::size_t From 1 to @ref max_rank.
	 */
	std::size_t get_rank() const noexcept;

	/**
	 * @brief Get the extents of the transformed axes.
	 *
	 * @return const std::array<std::int64_t, 3>& Outermost first, one past
	 * the rank.
	 */
	const std::array<std::int64_t, 3>& get_extents() const noexcept;

	/**
	 * @brief Get the number of transforms.
	 *
	 * @return std::int64_t Never zero.
	 */
	std::int64_t get_batch() const noexcept;

	/**
	 * @brief Get where the transforms read.
	 *
	 * @return const fourier_side_geometry& The input side.
	 */
	const fourier_side_geometry& get_input() const noexcept;

	/**
	 * @brief Get where the transforms write.
	 *
	 * @return const fourier_side_geometry& The output side.
	 */
	const fourier_side_geometry& get_output() const noexcept;

	/**
	 * @brief Hash the geometry.
	 *
	 * @return std::size_t The hash, equal for equal geometries.
	 */
	std::size_t hash() const noexcept;

	friend bool operator==(
		const fourier_transform_geometry &lhs,
		const fourier_transform_geometry &rhs
	) noexcept
	{
		return lhs.m_kind == rhs.m_kind &&
			lhs.m_rank == rhs.m_rank &&
			lhs.m_extents == rhs.m_extents &&
			lhs.m_batch == rhs.m_batch &&
			lhs.m_input == rhs.m_input &&
			lhs.m_output == rhs.m_output;
	}

	friend bool operator!=(
		const fourier_transform_geometry &lhs,
		const fourier_transform_geometry &rhs
	) noexcept
	{
		return !(lhs == rhs);
	}

private:
	fourier_transform_kind m_kind;
	std::size_t m_rank;
	std::array<std::int64_t, 3> m_extents;
	std::int64_t m_batch;
	fourier_side_geometry m_input;
	fourier_side_geometry m_output;
};

} // namespace cuda
} // namespace rexlib
