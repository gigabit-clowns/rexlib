// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief Get the frequency of an index along a full axis of a spectrum.
 *
 * The frequency is numpy.fft.fftfreq times the extent: the index itself up
 * to (extent - 1) / 2, and the index less the extent beyond, so that for an
 * even extent the index extent / 2 holds the frequency -extent / 2.
 *
 * @tparam Integer A signed integer type that holds the extent.
 * @param index The index, in [0, extent).
 * @param extent The number of samples of the axis.
 * @return Integer The frequency, in [-extent / 2, (extent - 1) / 2].
 */
template <typename Integer>
REXLIB_PORTABLE_FUNCTION
Integer signed_frequency(Integer index, Integer extent) noexcept;

} // namespace portable
} // namespace rexlib

#include "signed_frequency.inl"
