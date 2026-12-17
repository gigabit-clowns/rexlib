// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/dispatch/program_cache_key.hpp>
#include <rexlib/core/span.hpp>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace rexlib
{
namespace cuda
{

/**
 * @brief A sample of the half spectrum of a slice.
 *
 * Eight bytes, which a kernel loads at once.
 */
struct slice_sample
{
	/// The frequency along x, from 0.
	std::int16_t k_x;
	/// The frequency along y, signed.
	std::int16_t k_y;
	/// The shell of the frequency.
	std::uint16_t shell;
	/// The frequencies of the full spectrum the sample stands for: 1 on
	/// the column k_x = 0 and 2 elsewhere.
	std::uint16_t multiplicity;
};

/**
 * @brief The samples of the half spectrum of a slice that a matching sums,
 * packed by shell.
 *
 * They are the samples with a shell (portable::get_slice_shell): those
 * within the Nyquist shell, without the Nyquist column and row of an even
 * extent. They are sorted by shell, then by k_y and then by k_x, so the
 * samples of the shells up to any one are a prefix, and a matching that
 * stops at a shell reads no further.
 */
class slice_samples
{
public:
	/// The largest extent whose frequencies and shells fit a sample.
	static constexpr std::size_t max_extent = 65534;

	/**
	 * @brief List the samples of a slice.
	 *
	 * @param extent The extent n of the slice along each axis. At most
	 * max_extent.
	 *
	 * @throws std::invalid_argument If the extent is larger.
	 */
	explicit slice_samples(std::size_t extent);

	/**
	 * @brief Get the samples.
	 *
	 * @return span<const slice_sample> The samples, by shell.
	 */
	span<const slice_sample> get_samples() const noexcept;

	/**
	 * @brief Get where each shell ends.
	 *
	 * @return span<const std::int32_t> For each shell from 0 to n / 2, the
	 * number of samples of that shell and of those below.
	 */
	span<const std::int32_t> get_shell_ends() const noexcept;

private:
	std::vector<slice_sample> m_samples;
	std::vector<std::int32_t> m_shell_ends;
};

/**
 * @brief Count the samples of a slice without listing them.
 *
 * @param extent The extent n of the slice along each axis.
 * @return std::size_t The samples slice_samples lists for that extent.
 */
std::size_t count_slice_samples(std::size_t extent) noexcept;

/**
 * @brief The key of a table of slice_samples on a device.
 */
class slice_samples_key final
	: public program_cache_key
{
public:
	/// The tables of the samples of an extent.
	enum class table
	{
		/// slice_samples::get_samples.
		samples,
		/// slice_samples::get_shell_ends.
		shell_ends
	};

	/**
	 * @brief Construct the key of a table.
	 *
	 * @param ordinal The device.
	 * @param extent The extent n of the slice.
	 * @param which The table.
	 */
	slice_samples_key(int ordinal, std::size_t extent, table which) noexcept;

	std::size_t hash() const noexcept override;

	bool equals(const program_cache_key &other) const noexcept override;

private:
	int m_ordinal;
	std::size_t m_extent;
	table m_table;
};

} // namespace cuda
} // namespace rexlib
