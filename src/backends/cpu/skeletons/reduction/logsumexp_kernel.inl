// SPDX-License-Identifier: GPL-3.0-only

#include "logsumexp_kernel.hpp"

#include <cmath>
#include <limits>

namespace rexlib
{
namespace cpu
{

template <typename Accumulator, typename T>
inline
void logsumexp_kernel::seed(
	Accumulator &largest,
	double &sum,
	const T *value
) const noexcept
{
	largest = load(value);
	sum = 0.0;
}

template <typename Accumulator, typename T>
inline
void logsumexp_kernel::combine(
	Accumulator &largest,
	double &sum,
	const T *value
) const noexcept
{
	const auto element = static_cast<Accumulator>(load(value));
	if (element < largest)
	{
		sum += static_cast<double>(std::exp(element - largest));
	}
	else
	{
		absorb(largest, sum, element, 0.0);
	}
}

template <typename Accumulator>
inline
void logsumexp_kernel::merge(
	Accumulator &largest,
	double &sum,
	const Accumulator &other_largest,
	const double &other_sum
) const noexcept
{
	absorb(largest, sum, other_largest, other_sum);
}

template <typename U, typename Accumulator>
inline
void logsumexp_kernel::finalize(
	U *result,
	const Accumulator &largest,
	const double &sum,
	std::size_t /*count*/
) const noexcept
{
	const auto value = static_cast<double>(largest) + std::log1p(sum);
	store(result, static_cast<Accumulator>(value));
}

template <typename Accumulator>
inline
void logsumexp_kernel::identity(
	Accumulator &largest,
	double &sum
) const noexcept
{
	largest = -std::numeric_limits<Accumulator>::infinity();
	sum = -1.0;
}

template <typename Accumulator>
inline
void logsumexp_kernel::absorb(
	Accumulator &largest,
	double &sum,
	const Accumulator &other_largest,
	double other_sum
) noexcept
{
	if (other_largest > largest)
	{
		const auto scale = relative_exponential(largest, other_largest);
		sum = other_sum + (sum + 1.0) * scale;
		largest = other_largest;
	}
	else if (other_largest == largest)
	{
		sum += other_sum + 1.0;
	}
	else
	{
		const auto scale = relative_exponential(other_largest, largest);
		sum += (other_sum + 1.0) * scale;
	}
}

template <typename Accumulator>
inline
double logsumexp_kernel::relative_exponential(
	const Accumulator &element,
	const Accumulator &reference
) noexcept
{
	return std::exp(
		static_cast<double>(element) - static_cast<double>(reference)
	);
}

} // namespace cpu
} // namespace rexlib
