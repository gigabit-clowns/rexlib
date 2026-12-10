// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../differential/differential_case.hpp"
#include "../differential/tolerance.hpp"
#include "../differential/value_domain.hpp"
#include "elementwise_input_kind.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>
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
 * @brief An elementwise operation and what the cases that compare it need
 * to know about it.
 *
 * The cases of a category run over a list of subjects, one per operation:
 * which inputs the operation defines a result for and how closely each of
 * its outputs has to agree come from the subject, and the shapes and the
 * placements from the checks of `check_elementwise_agreement.hpp`.
 */
class elementwise_subject
{
public:
	/// The extents of an operand.
	using shape_type = std::vector<std::size_t>;
	/// The domain of each input of a case.
	using domain_set = std::vector<value_domain>;
	/// Gives the element type of each input from the type the pivot of the
	/// type rule takes.
	using input_types_maker =
		std::function<std::vector<numerical_type>(numerical_type)>;
	/// Gives the inputs of a type the operation defines a result for, as
	/// sets of domains that cover them together.
	using domain_sets_maker =
		std::function<std::vector<domain_set>(numerical_type)>;
	/// Gives how closely each output must agree for inputs of a type.
	using tolerances_maker =
		std::function<std::vector<tolerance>(numerical_type)>;

	/**
	 * @brief Construct the subject of an operation whose inputs all have
	 * the type of the pivot.
	 *
	 * @param operation The operation.
	 * @param admitted_type_count How many element types its type rule
	 * admits, worked out from the rule.
	 * @param make_domain_sets The inputs it defines a result for.
	 * @param make_tolerances How closely each output must agree.
	 * @throws std::invalid_argument If the operation is null or a maker is
	 * empty.
	 */
	elementwise_subject(
		std::shared_ptr<const operation> operation,
		std::size_t admitted_type_count,
		domain_sets_maker make_domain_sets,
		tolerances_maker make_tolerances
	);

	/**
	 * @brief Construct the subject of an operation whose inputs do not all
	 * have the type of the pivot.
	 *
	 * @param operation The operation.
	 * @param admitted_type_count How many element types its type rule
	 * admits for its pivot, worked out from the rule.
	 * @param make_input_types The element type of each input.
	 * @param make_domain_sets The inputs it defines a result for.
	 * @param make_tolerances How closely each output must agree.
	 * @throws std::invalid_argument If the operation is null or a maker is
	 * empty.
	 */
	elementwise_subject(
		std::shared_ptr<const operation> operation,
		std::size_t admitted_type_count,
		input_types_maker make_input_types,
		domain_sets_maker make_domain_sets,
		tolerances_maker make_tolerances
	);

	elementwise_subject(const elementwise_subject &other) = default;
	elementwise_subject(elementwise_subject &&other) noexcept = default;
	~elementwise_subject() = default;

	elementwise_subject& operator=(const elementwise_subject &other) = default;
	elementwise_subject&
	operator=(elementwise_subject &&other) noexcept = default;

	/**
	 * @brief Get the operation.
	 *
	 * @return const std::shared_ptr<const operation>& The operation.
	 */
	const std::shared_ptr<const operation>& get_operation() const noexcept;

	/**
	 * @brief Get the name of the operation.
	 *
	 * @return std::string The name.
	 */
	std::string get_name() const;

	/**
	 * @brief Get the number of inputs of the operation.
	 *
	 * @return std::size_t The number of inputs.
	 */
	std::size_t get_input_count() const;

	/**
	 * @brief Get how many element types the type rule is said to admit.
	 *
	 * @return std::size_t The count the subject was constructed with.
	 */
	std::size_t get_admitted_type_count() const noexcept;

	/**
	 * @brief Tell whether the type rule of the operation admits a type for
	 * its pivot.
	 *
	 * @param type The type.
	 * @return bool True if the operation deduces its outputs from inputs of
	 * the types that follow from it.
	 */
	bool admits(numerical_type type) const;

	/**
	 * @brief List the types the type rule of the operation admits.
	 *
	 * @return std::vector<numerical_type> The types, in the order of the
	 * enumeration.
	 */
	std::vector<numerical_type> list_admitted_types() const;

	/**
	 * @brief List the admitted types among a few, one of each size of
	 * element.
	 *
	 * @return std::vector<numerical_type> The admitted ones of `uint8`,
	 * `float16`, `int32`, `float64` and `complex_float64`, or every admitted
	 * type if none of those is.
	 */
	std::vector<numerical_type> list_sampled_types() const;

	/**
	 * @brief List the inputs of the cases of the operation.
	 *
	 * @param types The types to list them for; those the type rule does not
	 * admit are left out.
	 * @return std::vector<elementwise_input_kind> Every set of domains of
	 * each of the types.
	 */
	std::vector<elementwise_input_kind> list_input_kinds(
		span<const numerical_type> types
	) const;

	/**
	 * @brief Make the case of the operation on inputs of given extents.
	 *
	 * @param kind The types and the domains of the inputs.
	 * @param shapes The extents of each input.
	 * @return differential_case The case, with the outputs the operation
	 * deduces.
	 * @throws std::invalid_argument If the count of shapes is not that of
	 * the inputs or the operation rejects the inputs.
	 */
	differential_case make_case(
		const elementwise_input_kind &kind,
		const std::vector<shape_type> &shapes
	) const;

	/**
	 * @brief Make the case of the operation on inputs that all have the
	 * same extents.
	 *
	 * @param kind The types and the domains of the inputs.
	 * @param shape The extents of every input.
	 * @return differential_case The case, with the outputs the operation
	 * deduces.
	 * @throws std::invalid_argument If the operation rejects the inputs.
	 */
	differential_case make_case(
		const elementwise_input_kind &kind,
		const shape_type &shape
	) const;

	/**
	 * @brief Get how closely each output must agree for a type.
	 *
	 * @param type The type the pivot takes.
	 * @return std::vector<tolerance> The tolerance of each output.
	 */
	std::vector<tolerance> make_tolerances(numerical_type type) const;

	/**
	 * @brief Make the subject with the notable values of some types set
	 * apart, as values the two contexts are known to disagree on.
	 *
	 * `check_agreement_on_notable_values` leaves those types out, and
	 * `check_agreement_on_excepted_notable_values` compares them alone, in a
	 * test case that is expected to fail for as long as they disagree.
	 *
	 * @param types The types of the pivot whose notable values are set
	 * apart.
	 * @return elementwise_subject The subject, with those types set apart
	 * and no others.
	 * @throws std::invalid_argument If the type rule of the operation does
	 * not admit one of the types.
	 */
	elementwise_subject
	except_notable_values_of(std::vector<numerical_type> types) const;

	/**
	 * @brief Tell whether the notable values of a type are set apart.
	 *
	 * @param type The type the pivot takes.
	 * @return bool True if `except_notable_values_of` named the type.
	 */
	bool excepts_notable_values_of(numerical_type type) const noexcept;

	/**
	 * @brief Make the domains of an operation defined for every value of
	 * its inputs.
	 *
	 * @param input_count The number of inputs.
	 * @return domain_sets_maker Gives one set, of whole domains.
	 */
	static domain_sets_maker anywhere(std::size_t input_count);

	/**
	 * @brief Make the tolerances of an operation whose outputs must have
	 * the bits of the reference.
	 *
	 * @param output_count The number of outputs.
	 * @return tolerances_maker Gives an exact tolerance per output.
	 */
	static tolerances_maker exactly(std::size_t output_count);

private:
	std::shared_ptr<const operation> m_operation;
	std::size_t m_admitted_type_count;
	input_types_maker m_make_input_types;
	domain_sets_maker m_make_domain_sets;
	tolerances_maker m_make_tolerances;
	std::vector<numerical_type> m_excepted_notable_types;

	std::vector<numerical_type> make_input_types(numerical_type type) const;
};

} // namespace cuda
} // namespace rexlib
