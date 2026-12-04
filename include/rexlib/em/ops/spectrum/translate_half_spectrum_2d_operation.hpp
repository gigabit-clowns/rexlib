// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/operation/operation_declaration_macros.hpp>
#include <rexlib/em/em_component.hpp>
#include <rexlib/em/ops/spectrum/half_spectrum_translation_rules.hpp>

namespace rexlib
{
namespace em
{

/**
 * @brief Translate square images through their half spectra.
 *
 * `spectrum` has the core axes (n, n / 2 + 1), the half spectrum of an
 * image of n by n pixels as rfft2 returns it. `shift` has the core axis (2)
 * and holds the translation s = (s_x, s_y) of the image, in pixels.
 * `translated` has the core axes of `spectrum`, after the broadcast batch
 * axes of both inputs.
 *
 * `translated` is the half spectrum of the image moved by s. With X the
 * element of `spectrum` at the frequency k = (k_x, k_y), its element holds
 * X exp(-2 pi i (k_x s_x + k_y s_y) / n). The image is periodic, so a shift
 * of whole pixels rolls it, and the pixel at the index (y, x) moves to the
 * index (y + s_y, x + s_x).
 *
 * @par Frequencies
 * A frequency is a signed index: numpy.fft.fftfreq times n along the y
 * axis, and numpy.fft.rfftfreq times n along the x axis, the last one. For
 * an even n, the row n / 2 therefore holds the frequency -n / 2 and the
 * column n / 2 the frequency n / 2.
 */
REXLIB_DECLARE_OPERATION(
	translate_half_spectrum_2d,
	em_component,
	REXLIB_OPERANDS("translated"),
	REXLIB_OPERANDS("spectrum", "shift"),
	half_spectrum_translation_2d_shape_rule,
	half_spectrum_translation_type_rule
);

} // namespace em
} // namespace rexlib
