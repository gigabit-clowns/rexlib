// SPDX-License-Identifier: GPL-3.0-only

#include "logsumexp_tolerance.hpp"

#include <cmath>
#include <limits>
#include <utility>

namespace rexlib
{
namespace cuda
{

namespace
{

constexpr double infinity = std::numeric_limits<double>::infinity();

/// The unit roundoff of double.
const double double_roundoff = std::ldexp(1.0, -53);

/// The ULPs of the exponential in double, and of `log1p` in either
/// compute type, on either side.
constexpr double double_exponential_ulps = 1.0;
constexpr double log1p_ulps = 1.0;

/// What the compute type and the storage type of an element type round by.
struct rounding_limits
{
	/// The unit roundoff of the compute type.
	double compute_roundoff;
	/// The ULPs of the exponential in the compute type, on either side.
	double exponential_ulps;
	/// The least distance between two subnormal values of the compute
	/// type, half of which a rounding among them moves a value by at most.
	double compute_absolute;
	/// What rounding the compute type to the storage type moves a value by,
	/// relative to it.
	double storage_roundoff;
	/// What the same rounding moves a value by at most among subnormal
	/// values, where it is absolute.
	double storage_absolute;
	/// The least value that rounds to infinity in the storage type.
	double overflow;
};

rounding_limits get_limits(numerical_type type) noexcept
{
	const auto single = std::ldexp(1.0, -24);
	switch (type)
	{
	case numerical_type::float16:
		return {
			single,
			2.0,
			std::ldexp(1.0, -150),
			std::ldexp(1.0, -11) * (1.0 + single),
			std::ldexp(1.0, -25),
			65520.0
		};
	case numerical_type::float32:
		return {
			single,
			2.0,
			std::ldexp(1.0, -150),
			0.0,
			0.0,
			std::ldexp(2.0 - std::ldexp(1.0, -24), 127)
		};
	default:
		return {
			double_roundoff,
			1.0,
			std::ldexp(1.0, -1074),
			0.0,
			0.0,
			infinity
		};
	}
}

} // anonymous namespace

double measure_logsumexp_distance(
	numerical_type type,
	const logsumexp_line &line
)
{
	if (line.has_nan || line.has_positive_infinity || line.finite_count <= 1)
	{
		return 0.0;
	}

	const auto limits = get_limits(type);
	const auto steps = static_cast<double>(line.count - 1);
	// The rescalings and additions of a term: (1 + (2·k_d + 1)·u_d)^(n−1),
	// with a margin for the second order of their product.
	const auto per_step =
		(2.0 * double_exponential_ulps + 1.0) * double_roundoff * 1.001;
	const auto growth = std::expm1(
		std::log1p(2.0 * limits.exponential_ulps * limits.compute_roundoff) +
		steps * std::log1p(per_step)
	);
	const auto difference_error =
		2.0 * (limits.compute_roundoff + double_roundoff) * line.spread *
		(1.0 + growth);
	const auto relative = growth + difference_error / line.total;
	if (relative >= 0.5)
	{
		return infinity;
	}

	const auto logarithm = std::log(line.total);
	const auto shift = relative / (1.0 - relative);
	const auto result = line.largest + logarithm;
	const auto unit = limits.compute_roundoff;
	// The sum, converted to the compute type, rounds by u relative, which
	// moves its log1p by at most u; log1p adds 1 ULP of itself.
	const auto conversion = type == numerical_type::float64 ? 0.0 : unit;
	const auto one_side =
		shift + conversion +
		2.0 * log1p_ulps * unit * (logarithm + shift + conversion);
	const auto reach = std::fabs(result) + one_side;
	// What either side may give, rounded to the compute type, which may
	// carry a value just below the overflow onto it.
	const auto highest = reach * (1.0 + unit);
	const auto lowest = (std::fabs(result) - one_side) * (1.0 - unit);
	if (highest >= limits.overflow)
	{
		// Infinite on both sides when the least either may give overflows.
		return lowest >= limits.overflow ? 0.0 : infinity;
	}

	// The addition of the largest element rounds in the compute type, and
	// the result then to the storage type.
	const auto rounding = unit * reach + limits.compute_absolute +
		limits.storage_roundoff * highest + limits.storage_absolute;
	return 2.0 * (one_side + rounding);
}

tolerance make_logsumexp_tolerance(
	numerical_type type,
	std::vector<std::size_t> axes
)
{
	return tolerance::make_within_distances(
		[type, axes = std::move(axes)] (span<const const_array_ref> inputs)
		{
			const auto lines = measure_logsumexp_lines(
				inputs[0],
				make_span(axes)
			);
			std::vector<double> distances;
			distances.reserve(lines.size());
			for (const auto &line : lines)
			{
				distances.push_back(measure_logsumexp_distance(type, line));
			}
			return distances;
		}
	);
}

} // namespace cuda
} // namespace rexlib
