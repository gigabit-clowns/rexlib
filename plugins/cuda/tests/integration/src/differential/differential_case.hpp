// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "tolerance.hpp"
#include "value_domain.hpp"

#include <rexlib/core/dispatch/execution_context.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/ndarray/const_array_ref.hpp>
#include <rexlib/core/operation/operand_specification.hpp>
#include <rexlib/core/operation/operation.hpp>
#include <rexlib/core/span.hpp>

#include <cstddef>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Make the values an input takes from those drawn for it.
 *
 * It is given the drawn values, of the input's type and of the extents its
 * placement holds, and the context they are on, and gives values of the
 * same type and extents on that context.
 */
using input_preparation = std::function<
	array(const const_array_ref &values, const execution_context &context)
>;

/**
 * @brief An operation on operands of given types and extents, whose results
 * two contexts must agree on.
 */
class differential_case
{
public:
	/**
	 * @brief Construct a case whose outputs the operation deduces.
	 *
	 * @param operation The operation.
	 * @param inputs The type and the extents of each input.
	 * @param domains The values of each input.
	 * @param tolerances How closely each output must agree.
	 * @throws std::invalid_argument If the counts do not match the
	 * operation's, if the operation rejects the inputs, or if it does not
	 * deduce the type of every output.
	 * @throws std::out_of_range If the operation rejects the inputs so.
	 */
	differential_case(
		std::shared_ptr<const operation> operation,
		std::vector<operand_specification> inputs,
		std::vector<value_domain> domains,
		std::vector<tolerance> tolerances
	);

	/**
	 * @brief Construct a case with given outputs.
	 *
	 * The library is never left to allocate the outputs of such a case,
	 * since it would deduce other ones.
	 *
	 * @param operation The operation.
	 * @param outputs The type and the extents of each output.
	 * @param inputs The type and the extents of each input.
	 * @param domains The values of each input.
	 * @param tolerances How closely each output must agree.
	 * @throws std::invalid_argument If the counts do not match the
	 * operation's, or if it rejects the operands.
	 * @throws std::out_of_range If the operation rejects the operands so.
	 */
	differential_case(
		std::shared_ptr<const operation> operation,
		std::vector<operand_specification> outputs,
		std::vector<operand_specification> inputs,
		std::vector<value_domain> domains,
		std::vector<tolerance> tolerances
	);

	differential_case(const differential_case &other) = default;
	differential_case(differential_case &&other) noexcept = default;
	~differential_case() = default;

	differential_case& operator=(const differential_case &other) = default;
	differential_case& operator=(differential_case &&other) noexcept =
		default;

	/**
	 * @brief Get the operation.
	 *
	 * @return const operation& The operation.
	 */
	const operation& get_operation() const noexcept;

	/**
	 * @brief Get the type and the extents of each output.
	 *
	 * @return span<const operand_specification> The outputs.
	 */
	span<const operand_specification> get_outputs() const noexcept;

	/**
	 * @brief Get the type and the extents of each input.
	 *
	 * @return span<const operand_specification> The inputs.
	 */
	span<const operand_specification> get_inputs() const noexcept;

	/**
	 * @brief Get the values of each input.
	 *
	 * @return span<const value_domain> The domains.
	 */
	span<const value_domain> get_domains() const noexcept;

	/**
	 * @brief Prepare the values of an input from those drawn for it.
	 *
	 * @param input The input.
	 * @param preparation The preparation. Empty to take the drawn values.
	 * @throws std::out_of_range If @p input is not below the number of
	 * inputs.
	 */
	void set_preparation(std::size_t input, input_preparation preparation);

	/**
	 * @brief Get how the values of an input are prepared.
	 *
	 * @param input The input.
	 * @return const input_preparation& The preparation, empty when the
	 * input takes the drawn values.
	 * @throws std::out_of_range If @p input is not below the number of
	 * inputs.
	 */
	const input_preparation& get_preparation(std::size_t input) const;

	/**
	 * @brief Get how closely each output must agree.
	 *
	 * @return span<const tolerance> The tolerances.
	 */
	span<const tolerance> get_tolerances() const noexcept;

	/**
	 * @brief Check whether the library may allocate the outputs.
	 *
	 * @return true The outputs are those the operation deduces.
	 * @return false The outputs were given.
	 */
	bool are_outputs_deduced() const noexcept;

	/**
	 * @brief Describe the case, as "rexlib.ops.copy: int32 {3, 5} ->
	 * float64 {3, 5}".
	 *
	 * @return std::string The description.
	 */
	std::string describe() const;

private:
	std::shared_ptr<const operation> m_operation;
	std::vector<operand_specification> m_outputs;
	std::vector<operand_specification> m_inputs;
	std::vector<value_domain> m_domains;
	std::vector<input_preparation> m_preparations;
	std::vector<tolerance> m_tolerances;
	bool m_outputs_deduced;

	void check_counts() const;
};

} // namespace cuda
} // namespace rexlib
