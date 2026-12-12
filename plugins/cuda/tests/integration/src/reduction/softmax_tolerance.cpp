// SPDX-License-Identifier: GPL-3.0-only

#include "softmax_tolerance.hpp"

#include "logsumexp_tolerance.hpp"

#include <cmath>
#include <limits>
#include <utility>

namespace rexlib
{
namespace cuda
{

double measure_softmax_distance(
	numerical_type type,
	const logsumexp_line &line,
	double value
)
{
	if (
		line.has_nan || line.has_positive_infinity ||
		line.finite_count == 0 || std::isinf(value) ||
		(line.finite_count == 1 && value == line.largest)
	)
	{
		return 0.0;
	}

	const auto sum_error = measure_logsumexp_sum_error(type, line);
	const auto limits = get_logsumexp_rounding(type);
	const auto unit = limits.compute_roundoff;
	const auto conversion = type == numerical_type::float64 ? 0.0 : unit;
	const auto denominator = (1.0 - sum_error) * (1.0 - conversion);
	if (denominator <= 0.5)
	{
		return std::numeric_limits<double>::infinity();
	}

	const auto difference = std::expm1(unit * (line.largest - value));
	const auto factor =
		(1.0 + 2.0 * limits.exponential_ulps * unit) * (1.0 + unit);
	const auto relative = (1.0 + difference) * factor / denominator - 1.0;
	const auto result = std::exp(value - line.largest) / line.total;
	// Far below the largest the amplification overflows while the result
	// underflows: their product is the exponential of (x - M)(1 - u_c).
	const auto error = std::isinf(relative)
		? std::exp((value - line.largest) * (1.0 - unit)) / line.total *
			factor / denominator
		: relative * result;
	// Among subnormal values the exponential is within k_c of their
	// spacing, twice the absolute rounding, and the quotient within half
	// of it; the divisor, at least 1, only shrinks the first.
	const auto absolute =
		(2.0 * limits.exponential_ulps + 1.0) * limits.compute_absolute;
	const auto one_side = error + absolute;
	const auto rounding = limits.storage_roundoff * (result + one_side) +
		limits.storage_absolute;
	return 2.0 * (one_side + rounding);
}

tolerance make_softmax_tolerance(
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
			const auto elements = list_line_elements(
				inputs[0],
				make_span(axes)
			);
			std::vector<double> distances;
			distances.reserve(elements.size());
			for (const auto &element : elements)
			{
				distances.push_back(
					measure_softmax_distance(
						type,
						lines[element.line],
						element.value
					)
				);
			}
			return distances;
		}
	);
}

} // namespace cuda
} // namespace rexlib
