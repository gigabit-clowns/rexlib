// SPDX-License-Identifier: GPL-3.0-only

#pragma once

namespace rexlib
{
namespace cuda
{

/**
 * @brief The domain of each side of a transform.
 *
 * Along the halved axis, the innermost of a real transform along `n`
 * points, the real side holds `n` elements and the complex side, a half
 * spectrum, `n / 2 + 1`.
 */
enum class fourier_transform_kind
{
	/// Both sides are complex and hold the same extents.
	complex_to_complex,

	/// A real input becomes the half spectrum of a complex output.
	real_to_complex,

	/// A half spectrum becomes a real output.
	complex_to_real
};

} // namespace cuda
} // namespace rexlib
