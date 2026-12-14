// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <cstdint>
#include <vector>

namespace rexlib
{
namespace cuda
{

/// The square roots of some integers, as a kernel computes them.
struct device_square_roots
{
	/// `portable::rounded_square_root` of each integer.
	std::vector<std::uint64_t> rounded;
	/// `portable::floor_square_root` of each integer.
	std::vector<std::uint64_t> floor;
};

/**
 * @brief Compute the square roots of integers on the device of ordinal 0.
 *
 * @param values The integers, at most 2^62.
 * @return device_square_roots Their roots, as the device computes them.
 * @throws error If a call into CUDA fails.
 */
device_square_roots compute_device_square_roots(
	const std::vector<std::uint64_t> &values
);

} // namespace cuda
} // namespace rexlib
