// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "half_spectrum_radial_average_launcher.hpp"

#include <cstddef>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Adds the value of a real element to the sum of its shell.
 *
 * Defined in `half_spectrum_value_tally.hpp`, for a CUDA source.
 */
struct half_spectrum_value_tally;

/**
 * @brief Adds the squared modulus of a complex element to the sum of its
 * shell.
 *
 * Defined in `half_spectrum_power_tally.hpp`, for a CUDA source.
 */
struct half_spectrum_power_tally;

/**
 * @brief Adds the real part of the product of a complex element, conjugated,
 * and that of another half spectrum to the sum of their shell.
 *
 * Defined in `half_spectrum_cross_power_tally.hpp`, for a CUDA source.
 */
struct half_spectrum_cross_power_tally;

/**
 * @brief Adds two complex elements of two half spectra to the three sums
 * the correlation of their shell is made of.
 *
 * Defined in `half_spectrum_correlation_tally.hpp`, for a CUDA source.
 */
struct half_spectrum_correlation_tally;

/**
 * @brief The launchers of an operation that averages one or several half
 * spectra of some axes over their frequency shells.
 *
 * Declared here for the builder, which a host source compiles. Defined in
 * `half_spectrum_radial_average_launch.hpp`, which only a CUDA source
 * includes: the launch table source of the program instantiates this type
 * explicitly, and that is the one definition its builder links to.
 *
 * @tparam Op The operation. Its type rule has one pivot.
 * @tparam Tally What of the elements is averaged.
 * @tparam Rank The number of core axes of its half spectra, 2 or 3.
 */
template <typename Op, typename Tally, std::size_t Rank>
struct half_spectrum_radial_average_launchers
{
	using table_type =
		half_spectrum_radial_average_launch_table<Op::input_operand_count>;

	/**
	 * @brief Get the launchers.
	 *
	 * @return const table_type& One launcher for each element type the type
	 * rule of @p Op admits for its pivot, with null functions for the
	 * others.
	 */
	static const table_type& get() noexcept;
};

} // namespace cuda
} // namespace rexlib
