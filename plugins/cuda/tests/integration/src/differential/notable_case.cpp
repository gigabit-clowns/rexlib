// SPDX-License-Identifier: GPL-3.0-only

#include "notable_case.hpp"

#include "notable_values.hpp"

#include <rexlib/core/operation/operand_specification.hpp>

#include <cstddef>
#include <stdexcept>
#include <utility>

namespace rexlib
{
namespace cuda
{

differential_case make_notable_case(
	std::shared_ptr<const operation> operation,
	span<const numerical_type> types,
	std::vector<value_domain> domains,
	std::vector<tolerance> tolerances
)
{
	if (domains.size() != types.size())
	{
		throw std::invalid_argument(
			"make_notable_case: Expected a domain for each input."
		);
	}

	std::vector<operand_specification> inputs;
	inputs.reserve(types.size());
	for (std::size_t i = 0; i < types.size(); ++i)
	{
		const auto count = count_notable_values(types[i], domains[i]);
		if (count == 0)
		{
			throw std::invalid_argument(
				"make_notable_case: The domain of an input holds no notable "
				"value."
			);
		}

		operand_specification::shape_type extents(types.size(), 1);
		extents[i] = count;
		inputs.emplace_back(std::move(extents), types[i]);
	}

	return differential_case(
		std::move(operation),
		std::move(inputs),
		std::move(domains),
		std::move(tolerances)
	);
}

} // namespace cuda
} // namespace rexlib
