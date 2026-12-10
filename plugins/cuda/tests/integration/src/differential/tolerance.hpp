// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <cstdint>
#include <string>

namespace rexlib
{
namespace cuda
{

/**
 * @brief How closely two results of an operation must agree.
 *
 * Exact agreement compares bits, a NaN matching any NaN of its type. A bound
 * in units in the last place applies to each floating point component: two
 * NaN agree, a NaN agrees with nothing else, and two other values when as
 * many representable values or fewer lie between them, `-0` and `0` being
 * none apart and an infinity being the value after the largest finite one,
 * so that a result within its bound of the largest may overflow. A bound
 * relative to the modulus applies to the floating point element as a whole
 * (see @ref make_within_modulus). Under either bound two complex elements
 * with a NaN part beside an infinite one agree whatever the sign of the
 * infinity: C's Annex G counts such an element as an infinity whatever its
 * other part. Integers, booleans and characters always agree exactly.
 */
class tolerance
{
public:
	/**
	 * @brief Construct an exact tolerance.
	 */
	tolerance() noexcept;

	tolerance(const tolerance &other) = default;
	tolerance(tolerance &&other) noexcept = default;
	~tolerance() = default;

	tolerance& operator=(const tolerance &other) = default;
	tolerance& operator=(tolerance &&other) noexcept = default;

	/**
	 * @brief Make a bound in units in the last place.
	 *
	 * A bound of 0 is not exact: it lets `-0` and `0` agree.
	 *
	 * @param ulps The greatest distance allowed.
	 * @return tolerance The tolerance.
	 */
	static tolerance make_within_ulps(std::uint64_t ulps) noexcept;

	/**
	 * @brief Make a bound relative to the modulus of the expected element.
	 *
	 * Two finite elements agree when the modulus of their difference is at
	 * most so many epsilons of the modulus of the expected one, which is
	 * taken as at least the smallest normal value of the type so that the
	 * bound does not vanish among subnormal values. The epsilon is that of
	 * the type of the element, or of its parts. An element with a part that
	 * is not finite has no such distance, and its parts agree as within 0
	 * units in the last place.
	 *
	 * This is the bound of an operation whose error analysis is relative to
	 * the modulus, such as the product of two complex elements, a part of
	 * which may cancel and lose every digit.
	 *
	 * @param epsilons The greatest distance allowed.
	 * @return tolerance The tolerance.
	 */
	static tolerance make_within_modulus(std::uint64_t epsilons) noexcept;

	/**
	 * @brief Make a bound relative to the modulus of the expected element,
	 * taken as a given value at least.
	 *
	 * As @ref make_within_modulus(std::uint64_t), with a floor for the
	 * modulus above the smallest normal value. This is the bound of an
	 * operation whose error is absolute where its result is small: the
	 * logarithm of a complex element near one is near zero, while its error
	 * is that of the modulus of the element, an epsilon of one.
	 *
	 * @param epsilons The greatest distance allowed.
	 * @param floor The least value the modulus is taken as.
	 * @return tolerance The tolerance.
	 * @throws std::invalid_argument If @p floor is not finite and positive.
	 */
	static tolerance make_within_modulus(std::uint64_t epsilons, double floor);

	/**
	 * @brief Check whether agreement is exact.
	 *
	 * @return true Bits are compared.
	 * @return false Floating point components are compared to a bound.
	 */
	bool is_exact() const noexcept;

	/**
	 * @brief Check whether the bound is relative to the modulus.
	 *
	 * @return true Finite elements are compared by the modulus of their
	 * difference.
	 * @return false Components are compared one by one.
	 */
	bool is_relative_to_modulus() const noexcept;

	/**
	 * @brief Get the bound in units in the last place.
	 *
	 * @return std::uint64_t The greatest distance allowed.
	 * @pre The tolerance is a bound in units in the last place.
	 */
	std::uint64_t get_ulps() const noexcept;

	/**
	 * @brief Get the bound in epsilons of the modulus.
	 *
	 * @return std::uint64_t The greatest distance allowed.
	 * @pre The tolerance is relative to the modulus.
	 */
	std::uint64_t get_epsilons() const noexcept;

	/**
	 * @brief Get the least value the modulus is taken as.
	 *
	 * @return double The floor, or zero if the bound has none of its own.
	 * @pre The tolerance is relative to the modulus.
	 */
	double get_floor() const noexcept;

	/**
	 * @brief Describe the tolerance, as "exact", "within 3 ULP",
	 * "within 3 epsilons of the modulus" or "within 3 epsilons of the
	 * modulus, taken as 1 at least".
	 *
	 * @return std::string The description.
	 */
	std::string describe() const;

private:
	enum class kind
	{
		exact,
		ulps,
		modulus,
	};

	kind m_kind;
	std::uint64_t m_bound;
	double m_floor;

	tolerance(kind bound_kind, std::uint64_t bound, double floor) noexcept;
};

} // namespace cuda
} // namespace rexlib
