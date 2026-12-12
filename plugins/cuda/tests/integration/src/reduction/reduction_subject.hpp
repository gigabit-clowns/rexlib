// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../differential/differential_case.hpp"
#include "../differential/tolerance.hpp"
#include "../differential/value_domain.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/operation/operation.hpp>
#include <rexlib/ops/parameters/axis_list.hpp>

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace rexlib
{
namespace cuda
{

/**
 * @brief An operation along some axes that the device is checked against
 * the CPU on: how to make it along some axes, and how closely the two must
 * agree.
 *
 * The operation takes one input and gives one output, whose type its type
 * rule deduces from the input's: a reduction, a reduction followed by a
 * map of every element, as `softmax`, or a scan along one axis, as
 * `cumulative_sum`, whose outputs have the extents of their input.
 */
class reduction_subject
{
public:
	/// Makes the operation that reduces along some axes, keeping them with
	/// an extent of one or not.
	using operation_maker = std::function<
		std::shared_ptr<const operation>(ops::axis_list, bool)
	>;

	/// Makes the domain of the input of the arrays swept across layouts,
	/// for an input type.
	using domain_maker = std::function<value_domain(numerical_type)>;

	/// Makes the domain of the input of a large array, for an input type
	/// and the number of elements folded into each output element; none
	/// leaves that type out of the large arrays.
	using large_domain_maker = std::function<
		std::optional<value_domain>(numerical_type, std::uint64_t)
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
	 * @brief Get the subject with reductions over no elements left out,
	 * for an operation whose shape rule rejects them.
	 *
	 * @return reduction_subject The subject, admitting no empty axes.
	 */
	reduction_subject without_empty_axes() const;

	/**
	 * @brief Check whether the operation reduces axes without elements.
	 *
	 * @return true Its shape rule admits them, as by default.
	 * @return false Its shape rule rejects them.
	 */
	bool admits_empty_axes() const noexcept;

	/**
	 * @brief Get the subject with the cases that keep the reduced axes left
	 * out, for an operation that has no such choice.
	 *
	 * @return reduction_subject The subject, whose operation is made only
	 * without keeping the axes.
	 */
	reduction_subject without_kept_axes() const;

	/**
	 * @brief Check whether the operation can keep the axes it reduces.
	 *
	 * @return true Its output can keep them with an extent of one, as by
	 * default.
	 * @return false It has no such choice.
	 */
	bool keeps_axes() const noexcept;

	/**
	 * @brief Get the subject with the cases along other than one axis left
	 * out, for an operation along one axis, as a scan.
	 *
	 * @return reduction_subject The subject, whose operation is made only
	 * along one axis.
	 */
	reduction_subject along_one_axis() const;

	/**
	 * @brief Check whether the operation takes one axis only.
	 *
	 * @return true It is made only along one axis.
	 * @return false It takes any set of axes, as by default.
	 */
	bool takes_one_axis() const noexcept;

	/**
	 * @brief Get the subject with another domain for the arrays it sweeps
	 * across layouts.
	 *
	 * @param make_domain The maker of the domain.
	 * @return reduction_subject The subject.
	 * @throws std::invalid_argument If @p make_domain is empty.
	 */
	reduction_subject with_domain(domain_maker make_domain) const;

	/**
	 * @brief Make the domain of the input of an array swept across
	 * layouts.
	 *
	 * By default, automatic: the drawer's for the type.
	 *
	 * @param type The element type of the input.
	 * @return value_domain The domain.
	 */
	value_domain make_domain(numerical_type type) const;

	/**
	 * @brief Get the subject with another domain for its large arrays.
	 *
	 * @param make_large_domain The maker of the domain.
	 * @return reduction_subject The subject.
	 * @throws std::invalid_argument If @p make_large_domain is empty.
	 */
	reduction_subject with_large_domain(
		large_domain_maker make_large_domain
	) const;

	/**
	 * @brief Make the domain of the input of a large array.
	 *
	 * By default, whole numbers small enough that every partial sum of a
	 * line stays a whole number no larger than 2^24, which every
	 * accumulator holds exactly.
	 *
	 * @param type The element type of the input.
	 * @param reduced The number of elements folded into each output
	 * element.
	 * @return std::optional<value_domain> The domain, or none to leave the
	 * type out.
	 */
	std::optional<value_domain> make_large_domain(
		numerical_type type,
		std::uint64_t reduced
	) const;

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
	domain_maker m_make_domain;
	large_domain_maker m_make_large_domain;
	bool m_admits_empty_axes;
	bool m_keeps_axes;
	bool m_takes_one_axis;
};

} // namespace cuda
} // namespace rexlib
