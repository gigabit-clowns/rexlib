// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <cstddef>
#include <cstdint>

namespace rexlib
{
namespace cpu
{

/**
 * @brief The frequencies of the half spectrum of a signal of N samples
 * along each axis.
 *
 * A frequency is a signed index. An axis of N elements holds the
 * frequencies 0 to (N - 1) / 2 followed by the negative ones, as
 * numpy.fft.fftfreq times N. The last axis holds the N / 2 + 1 frequencies
 * from 0 on, as numpy.fft.rfftfreq times N, and each of its elements also
 * stands for the opposite frequency.
 */
class half_spectrum_frequencies
{
public:
	/**
	 * @brief Construct the frequencies of a signal.
	 *
	 * @param extent The number of samples N along each axis. Positive.
	 */
	explicit half_spectrum_frequencies(std::size_t extent) noexcept;

	/**
	 * @brief Get the number of samples along each axis.
	 *
	 * @return std::size_t The extent N.
	 */
	std::size_t get_extent() const noexcept;

	/**
	 * @brief Get the number of frequency shells.
	 *
	 * @return std::size_t N / 2 + 1, rounded down: the shells 0 to N / 2.
	 */
	std::size_t get_shell_count() const noexcept;

	/**
	 * @brief Square the frequency of an element of an axis of N elements.
	 *
	 * @param index The index of the element. Less than N.
	 * @return std::uint64_t The square of its signed frequency.
	 */
	std::uint64_t square_frequency(std::size_t index) const noexcept;

	/**
	 * @brief Get the number of frequencies an element of the last axis
	 * stands for.
	 *
	 * @param column The index of the element along the last axis. At most
	 * N / 2.
	 * @return std::uint64_t 1 for the frequency 0 and, with an even N, for
	 * N / 2, which are their own opposites. 2 for any other.
	 */
	std::uint64_t get_multiplicity(std::size_t column) const noexcept;

private:
	std::size_t m_extent;
};

} // namespace cpu
} // namespace rexlib

#include "half_spectrum_frequencies.inl"
