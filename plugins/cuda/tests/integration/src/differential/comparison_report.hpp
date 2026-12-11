// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "tolerance.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace rexlib
{
namespace cuda
{

/**
 * @brief How two bases of an operand differ, element by element.
 *
 * The elements a view reaches are compared under a tolerance; the others,
 * which an operation must leave as they were, are compared exactly.
 */
class comparison_report
{
public:
	/**
	 * @brief Compare two bases.
	 *
	 * @param type The element type.
	 * @param bound How closely the elements of the view must agree.
	 * @param expected The bytes of the base that holds the expected values.
	 * @param actual The bytes of the base to check.
	 * @param view_positions The positions in the base, in elements, of the
	 * elements of the view, in its order.
	 * @param distances Under a bound on the distance of each element, the
	 * distance of each element of the view, in its order; empty otherwise.
	 * @throws std::invalid_argument If the bases differ in size, are not a
	 * whole number of elements of @p type, a position lies outside them, or
	 * the distances are not one per element of the view under a bound on
	 * the distance of each element.
	 */
	comparison_report(
		numerical_type type,
		const tolerance &bound,
		span<const unsigned char> expected,
		span<const unsigned char> actual,
		span<const std::size_t> view_positions,
		span<const double> distances = span<const double>()
	);

	comparison_report(const comparison_report &other) = default;
	comparison_report(comparison_report &&other) noexcept = default;
	~comparison_report() = default;

	comparison_report& operator=(const comparison_report &other) = default;
	comparison_report& operator=(comparison_report &&other) noexcept =
		default;

	/**
	 * @brief Get the number of elements of the bases.
	 *
	 * @return std::size_t The number compared.
	 */
	std::size_t get_element_count() const noexcept;

	/**
	 * @brief Get the number of elements that do not agree.
	 *
	 * @return std::size_t The number.
	 */
	std::size_t get_difference_count() const noexcept;

	/**
	 * @brief Check whether every element agrees.
	 *
	 * @return true No element differs.
	 * @return false Some element differs.
	 */
	bool agrees() const noexcept;

	/**
	 * @brief Get the greatest distance between two finite floating point
	 * components of the view that do not agree.
	 *
	 * @return std::uint64_t The distance in units in the last place, 0 when
	 * no such components differ.
	 */
	std::uint64_t get_worst_ulps() const noexcept;

	/**
	 * @brief Get the greatest distance between two finite floating point
	 * elements of the view, whether they agree or not.
	 *
	 * This is what a bound is checked against: it tells how much of the
	 * bound the results use.
	 *
	 * @return double The distance in the unit of the tolerance: epsilons of
	 * the modulus or of the magnitude under a bound relative to one, the
	 * fraction of its distance the furthest component uses under a bound on
	 * the distance of each element, and units in the last place of the
	 * component that is furthest otherwise. 0 when the view holds no such
	 * elements.
	 */
	double get_greatest_distance() const noexcept;

	/**
	 * @brief Describe the result: how many elements differ, the worst
	 * distance, and the first differences, each with its index in the view
	 * or its position outside it and both values.
	 *
	 * @return std::string The description.
	 */
	std::string describe() const;

private:
	std::size_t m_element_count;
	std::size_t m_difference_count;
	std::uint64_t m_worst_ulps;
	double m_worst_relative;
	double m_greatest_distance;
	std::string m_unit;
	std::vector<std::string> m_examples;
};

} // namespace cuda
} // namespace rexlib
