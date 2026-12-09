// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "operand_placement.hpp"

#include <cstddef>
#include <optional>
#include <string>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Where an output of an operation lies for one run of it.
 *
 * An output is left for the library to allocate, has a placement of its
 * own, or is an input: the operation then writes the view it reads.
 */
class output_placement
{
public:
	/**
	 * @brief Leave the output for the library to allocate.
	 *
	 * @return output_placement The placement.
	 */
	static output_placement make_allocated() noexcept;

	/**
	 * @brief Give the output a placement of its own.
	 *
	 * @param placement Where the output lies.
	 * @return output_placement The placement.
	 */
	static output_placement make_placed(
		const operand_placement &placement
	) noexcept;

	/**
	 * @brief Place the output on an input.
	 *
	 * @param input The index of the input whose view the output is.
	 * @return output_placement The placement.
	 */
	static output_placement make_on_input(std::size_t input) noexcept;

	output_placement(const output_placement &other) = default;
	output_placement(output_placement &&other) noexcept = default;
	~output_placement() = default;

	output_placement& operator=(const output_placement &other) = default;
	output_placement& operator=(output_placement &&other) noexcept = default;

	/**
	 * @brief Check whether the library allocates the output.
	 *
	 * @return true The output has no placement and is not an input.
	 * @return false The output is given to the operation.
	 */
	bool is_allocated() const noexcept;

	/**
	 * @brief Check whether the output is an input.
	 *
	 * @return true The output is the view of an input.
	 * @return false The output is not an input.
	 */
	bool is_on_input() const noexcept;

	/**
	 * @brief Get the placement of the output.
	 *
	 * @return const operand_placement& Where the output lies.
	 * @pre The output has a placement of its own.
	 */
	const operand_placement& get_placement() const noexcept;

	/**
	 * @brief Get the input the output is.
	 *
	 * @return std::size_t The index of the input.
	 * @pre The output is an input.
	 */
	std::size_t get_input() const noexcept;

	/**
	 * @brief Describe the placement, as "allocated by the library",
	 * "on input 1" or what its own placement describes.
	 *
	 * @return std::string The description.
	 */
	std::string describe() const;

private:
	std::optional<operand_placement> m_placement;
	std::optional<std::size_t> m_input;

	output_placement(
		std::optional<operand_placement> placement,
		std::optional<std::size_t> input
	) noexcept;
};

} // namespace cuda
} // namespace rexlib
