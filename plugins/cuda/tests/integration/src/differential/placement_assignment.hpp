// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "operand_placement.hpp"
#include "output_placement.hpp"

#include <rexlib/core/span.hpp>

#include <string>
#include <vector>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Where every operand of an operation lies for one run of it.
 */
class placement_assignment
{
public:
	/**
	 * @brief Construct an assignment.
	 *
	 * @param outputs The placement of each output.
	 * @param inputs The placement of each input.
	 * @throws std::invalid_argument If an output is on an input the
	 * assignment does not have, on the input another output is on, or on
	 * an input that is broadcast, whose elements repeat.
	 */
	placement_assignment(
		std::vector<output_placement> outputs,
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
	 * @return span<const output_placement> The placements.
	 */
	span<const output_placement> get_outputs() const noexcept;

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
	std::vector<output_placement> m_outputs;
	std::vector<operand_placement> m_inputs;
};

} // namespace cuda
} // namespace rexlib
