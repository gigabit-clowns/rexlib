// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// A0 spike. Element functors in value form: T operator()(T...) over the
// compute type, with no load and no store.

#include "numerical.hpp"

namespace rexlib
{
namespace portable
{

struct add_functor
{
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	T operator()(T x, T y) const noexcept
	{
		return sum_of(x, y);
	}
};

struct floor_divide_functor
{
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	T operator()(T x, T y) const noexcept
	{
		return floor_div(x, y);
	}
};

struct round_functor
{
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	T operator()(T x) const noexcept
	{
		return round_half_to_even(x);
	}
};

struct sign_functor
{
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	T operator()(T x) const noexcept
	{
		return sign_of(x);
	}
};

struct conjugated_product_functor
{
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	T operator()(T x, T y) const noexcept
	{
		return conjugated_product_of(x, y);
	}
};

} // namespace portable
} // namespace rexlib
