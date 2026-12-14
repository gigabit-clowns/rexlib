// SPDX-License-Identifier: GPL-3.0-only

#include "matrix_product_tolerance.hpp"

#include "vecdot_tolerance.hpp"

#include <vector>

namespace rexlib
{
namespace cuda
{

tolerance make_matrix_product_tolerance(
	numerical_type type,
	matrix_product_form form
)
{
	const auto category = get_category(type);
	if (category != numerical_type_category::floating_point &&
		category != numerical_type_category::complex)
	{
		return tolerance();
	}

	return tolerance::make_within_distances(
		[type, form] (span<const const_array_ref> inputs)
		{
			const auto lines =
				measure_matrix_product_lines(inputs[0], inputs[1], form);
			std::vector<double> distances;
			distances.reserve(lines.size());
			for (const auto &line : lines)
			{
				distances.push_back(measure_vecdot_distance(type, line));
			}
			return distances;
		}
	).with_unspecified_special_values();
}

} // namespace cuda
} // namespace rexlib
