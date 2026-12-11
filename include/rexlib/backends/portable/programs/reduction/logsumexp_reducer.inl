// SPDX-License-Identifier: GPL-3.0-only

#include "logsumexp_reducer.hpp"

#include <cmath>
#include <limits>

namespace rexlib
{
namespace portable
{

template <typename A, typename T>
REXLIB_PORTABLE_FUNCTION inline
A logsumexp_reducer::lift(T value) const noexcept
{
	using V = typename A::value_type;
	return A{ static_cast<V>(value), 0.0 };
}

template <typename A, typename T>
REXLIB_PORTABLE_FUNCTION inline
A logsumexp_reducer::accumulate(A accumulator, T value) const noexcept
{
	using V = typename A::value_type;
	using std::exp;

	const auto element = static_cast<V>(value);
	if (element < accumulator.largest)
	{
		accumulator.sum +=
			static_cast<double>(exp(element - accumulator.largest));
		return accumulator;
	}
	return merge(accumulator, A{ element, 0.0 });
}

template <typename A>
REXLIB_PORTABLE_FUNCTION inline
A logsumexp_reducer::merge(A accumulator, A other) const noexcept
{
	using std::exp;

	// Each side's largest element counts as 1 beside its sum. A NaN on
	// either side reaches the last branch, whose exponential is a NaN.
	if (other.largest > accumulator.largest)
	{
		const auto scale = exp(
			static_cast<double>(accumulator.largest) -
			static_cast<double>(other.largest)
		);
		return A{
			other.largest,
			other.sum + (accumulator.sum + 1.0) * scale
		};
	}
	if (other.largest == accumulator.largest)
	{
		accumulator.sum += other.sum + 1.0;
		return accumulator;
	}
	const auto scale = exp(
		static_cast<double>(other.largest) -
		static_cast<double>(accumulator.largest)
	);
	accumulator.sum += (other.sum + 1.0) * scale;
	return accumulator;
}

template <typename A>
REXLIB_PORTABLE_FUNCTION inline
typename A::value_type logsumexp_reducer::finalize(
	A accumulator,
	std::size_t /*count*/
) const noexcept
{
	using V = typename A::value_type;
	using std::log1p;

	return static_cast<V>(
		static_cast<double>(accumulator.largest) + log1p(accumulator.sum)
	);
}

template <typename A>
REXLIB_PORTABLE_FUNCTION inline
A logsumexp_reducer::identity() const noexcept
{
	using V = typename A::value_type;
	return A{ -std::numeric_limits<V>::infinity(), -1.0 };
}

} // namespace portable
} // namespace rexlib
