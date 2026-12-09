// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "operand_placement.hpp"

#include <rexlib/core/span.hpp>

#include <optional>
#include <string>
#include <vector>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Where every operand of an operation lies for one run of it.
 *
 * An output without a placement is left for the library to allocate.
 */
class placement_assignment
{
public:
	/**
	 * @brief Construct an assignment.
	 *
	 * @param outputs The placement of each output, or none.
	 * @param inputs The placement of each input.
	 */
	placement_assignment(
		std::vector<std::optional<operand_placement>> outputs,
		std::vector<operand_placement> inputs
	);

	placement_assignment(const placement_assignment &other) = default;
	placement_assignment(placement_assignment &&other) noexcept = default;
	~placement_assignment() = default;

	placement_assignment& operator=(const placement_assignment &other) =
		default;
	placement_assignment& operator=(placement_assignment &&other) noexcept =
		default;

	/**
	 * @brief Get the placement of each output.
	 *
	 * @return span<const std::optional<operand_placement>> The placements,
	 * none where the library allocates the output.
	 */
	span<const std::optional<operand_placement>> get_outputs() const noexcept;

	/**
	 * @brief Get the placement of each input.
	 *
	 * @return span<const operand_placement> The placements.
	 */
	span<const operand_placement> get_inputs() const noexcept;

	/**
	 * @brief Describe the assignment, as "inputs: strided in device memory;
	 * outputs: allocated by the library".
	 *
	 * @return std::string The description.
	 */
	std::string describe() const;

private:
	std::vector<std::optional<operand_placement>> m_outputs;
	std::vector<operand_placement> m_inputs;
};

} // namespace cuda
} // namespace rexlib
