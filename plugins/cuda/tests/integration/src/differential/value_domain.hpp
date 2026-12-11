// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/numerical/numerical_type.hpp>

#include <string>

namespace rexlib
{
namespace cuda
{

/**
 * @brief The values the elements of an operand are drawn from.
 *
 * A domain is automatic, which leaves the interval to the draw; the closed
 * interval between two finite bounds; or notable, which is the few values
 * of the element type where arithmetic changes regime (see
 * @ref list_notable_reals and @ref list_notable_integers), all of them or
 * those an interval holds. The bounds hold for every component of a complex
 * element.
 */
class value_domain
{
public:
	/**
	 * @brief Construct an automatic domain.
	 */
	value_domain() noexcept;

	/**
	 * @brief Construct the domain of the values between two bounds.
	 *
	 * @param low The least value, included.
	 * @param high The greatest value, included.
	 * @throws std::invalid_argument If a bound is not finite or @p low is
	 * greater than @p high.
	 */
	value_domain(double low, double high);

	value_domain(const value_domain &other) = default;
	value_domain(value_domain &&other) noexcept = default;
	~value_domain() = default;

	value_domain& operator=(const value_domain &other) = default;
	value_domain& operator=(value_domain &&other) noexcept = default;

	/**
	 * @brief Get the finite values of a type, as an interval.
	 *
	 * Every value of the interval converts to the type without leaving its
	 * range: the bounds of the 64 bit integers are the doubles nearest to
	 * them inside the range. A complex type gives the interval of its
	 * components.
	 *
	 * @param type The element type.
	 * @return value_domain The interval.
	 * @throws std::invalid_argument If @p type is not an element type.
	 */
	static value_domain make_type_range(numerical_type type);

	/**
	 * @brief Get the notable values of whatever type the operand has.
	 *
	 * @return value_domain The domain, which holds every notable value
	 * until it is intersected with an interval.
	 */
	static value_domain make_notable() noexcept;

	/**
	 * @brief Get the whole numbers between two bounds.
	 *
	 * A floating point or complex operand drawn from it takes only whole
	 * values, whose sums and differences are exact while they stay small
	 * enough. An integer operand takes whole values anyway.
	 *
	 * @param low The least value, included.
	 * @param high The greatest value, included.
	 * @return value_domain The domain.
	 * @throws std::invalid_argument If a bound is not finite, @p low is
	 * greater than @p high, or no whole number lies between them.
	 */
	static value_domain make_whole_numbers(double low, double high);

	/**
	 * @brief Get the two signs, -1 and 1.
	 *
	 * The whole numbers of [-1, 1] but zero: any product of them is exact
	 * and is a sign again, however long, where a product of other values
	 * soon overflows or underflows.
	 *
	 * @return value_domain The domain.
	 */
	static value_domain make_signs() noexcept;

	/**
	 * @brief Check whether the domain is automatic.
	 *
	 * @return true The draw picks the interval.
	 * @return false The domain is an interval.
	 */
	bool is_automatic() const noexcept;

	/**
	 * @brief Check whether the domain is notable.
	 *
	 * @return true The values are the notable ones of the element type.
	 * @return false The values are those of an interval.
	 */
	bool is_notable() const noexcept;

	/**
	 * @brief Check whether the domain holds whole numbers only.
	 *
	 * @return true The values are the whole numbers of the interval.
	 * @return false Otherwise.
	 */
	bool is_whole() const noexcept;

	/**
	 * @brief Check whether the domain leaves zero out.
	 *
	 * @return true The values are the whole numbers of the interval but
	 * zero.
	 * @return false Otherwise.
	 */
	bool is_nonzero() const noexcept;

	/**
	 * @brief Get the least value.
	 *
	 * @return double The lower bound, included. Minus infinity for a
	 * notable domain that no interval restricts.
	 * @pre The domain is not automatic.
	 */
	double get_low() const noexcept;

	/**
	 * @brief Get the greatest value.
	 *
	 * @return double The upper bound, included. Infinity for a notable
	 * domain that no interval restricts.
	 * @pre The domain is not automatic.
	 */
	double get_high() const noexcept;

	/**
	 * @brief Restrict the domain to the values another one holds too.
	 *
	 * An automatic domain holds every value, so it gives the other one. A
	 * notable domain and an interval share the notable values inside the
	 * interval, which is then not taken to the range of any type.
	 *
	 * @param other The other domain.
	 * @return value_domain The values both hold.
	 * @throws std::invalid_argument If their bounds share no value.
	 */
	value_domain intersect(const value_domain &other) const;

	/**
	 * @brief Describe the domain, as "[low, high]", "automatic", "notable",
	 * "notable in [low, high]", "whole in [low, high]" or "nonzero whole in
	 * [low, high]".
	 *
	 * @return std::string The description.
	 */
	std::string describe() const;

private:
	bool m_automatic;
	bool m_notable;
	bool m_whole;
	bool m_nonzero;
	double m_low;
	double m_high;

	value_domain(
		bool notable,
		bool whole,
		bool nonzero,
		double low,
		double high
	) noexcept;
};

} // namespace cuda
} // namespace rexlib
