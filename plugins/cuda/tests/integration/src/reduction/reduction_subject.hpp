// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../differential/differential_case.hpp"
#include "../differential/tolerance.hpp"
#include "../differential/value_domain.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/operation/operation.hpp>
#include <rexlib/ops/parameters/axis_list.hpp>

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
 * @brief A reduction that the device is checked against the CPU on: how
 * to make it along some axes, and how closely the two must agree.
 *
 * The reduction takes one input and gives one output, whose type its type
 * rule deduces from the input's.
 */
class reduction_subject
{
public:
	/// Makes the operation that reduces along some axes, keeping them with
	/// an extent of one or not.
	using operation_maker = std::function<
		std::shared_ptr<const operation>(ops::axis_list, bool)
	>;

	/// Makes the tolerance of the output for an input type and the axes
	/// reduced.
	using tolerance_maker =
		std::function<tolerance(numerical_type, ops::axis_list)>;

	/**
	 * @brief Construct a subject.
	 *
	 * @param make_operation Makes the operation.
	 * @param make_tolerance Makes the tolerance.
	 * @param admitted_type_count The number of input types the operation
	 * admits, which the drivers check, so that a change of its type rule
	 * shows.
	 */
	reduction_subject(
		operation_maker make_operation,
		tolerance_maker make_tolerance,
		std::size_t admitted_type_count
	);

	reduction_subject(const reduction_subject &other) = default;
	reduction_subject(reduction_subject &&other) noexcept = default;
	~reduction_subject() = default;

	reduction_subject& operator=(const reduction_subject &other) = default;
	reduction_subject& operator=(reduction_subject &&other) noexcept =
		default;

	/**
	 * @brief Get the name of the operation.
	 *
	 * @return std::string The name.
	 */
	std::string get_name() const;

	/**
	 * @brief Get the number of input types the operation is meant to admit.
	 *
	 * @return std::size_t The number.
	 */
	std::size_t get_admitted_type_count() const noexcept;

	/**
	 * @brief List the input types the operation admits.
	 *
	 * @return std::vector<numerical_type> The types, in the order of their
	 * values.
	 */
	std::vector<numerical_type> list_admitted_types() const;

	/**
	 * @brief Make the case of a reduction.
	 *
	 * @param type The type of the input.
	 * @param extents The extents of the input.
	 * @param axes The axes reduced.
	 * @param keep_dimensions Whether the output keeps them.
	 * @param domain The values of the input.
	 * @return differential_case The case, whose output is deduced.
	 */
	differential_case make_case(
		numerical_type type,
		std::vector<std::size_t> extents,
		ops::axis_list axes,
		bool keep_dimensions,
		const value_domain &domain
	) const;

private:
	operation_maker m_make_operation;
	tolerance_maker m_make_tolerance;
	std::size_t m_admitted_type_count;
};

} // namespace cuda
} // namespace rexlib
