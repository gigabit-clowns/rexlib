// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

#include <cstddef>

namespace rexlib
{
namespace portable
{

/**
 * @brief An element of an arithmetic progression.
 *
 * Computes for one element what the `arange` operation computes for each.
 * It holds the parameters of the operation and takes the position of the
 * element.
 *
 * @tparam T The type the elements are computed in, a real one.
 */
template <typename T>
class arange_functor
{
public:
	/**
	 * @brief Construct the functor of a progression.
	 *
	 * @param start The first element.
	 * @param step The difference between an element and the one before.
	 */
	REXLIB_PORTABLE_FUNCTION
	arange_functor(T start, T step) noexcept;

	/**
	 * @brief Compute the element at a position.
	 *
	 * @param index The position of the element, from zero.
	 * @return T The start plus the position times the step. For an
	 * integer the position, the product and the sum wrap to the type.
	 */
	REXLIB_PORTABLE_FUNCTION
	T operator()(std::size_t index) const noexcept;

private:
	T m_start;
	T m_step;
};

} // namespace portable
} // namespace rexlib

#include "arange_functor.inl"
