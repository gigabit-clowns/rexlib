// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/ndarray/const_array_ref.hpp>
#include <rexlib/core/span.hpp>

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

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
 * relative to the modulus, or to a magnitude the case names, applies to the
 * floating point element as a whole (see @ref make_within_modulus and
 * @ref make_within_magnitude). A bound on the distance of each element,
 * which the case works out from its inputs, applies to each component (see
 * @ref make_within_distances). Under any bound two complex elements with a
 * NaN part beside an infinite one agree whatever the sign of the infinity:
 * C's Annex G counts such an element as an infinity whatever its other
 * part. A bound may also leave the special values unspecified (see
 * @ref with_unspecified_special_values). Integers, booleans and characters
 * always agree exactly.
 */
class tolerance
{
public:
	/**
	 * @brief Works out the greatest distance allowed to each element of an
	 * output from the inputs of a case.
	 *
	 * It is called with the inputs as the operation took them: host views
	 * of the extents of the case, whatever layout the run gave them. It
	 * returns one distance per element of the output, in row-major order.
	 */
	using distance_function =
		std::function<std::vector<double>(span<const const_array_ref>)>;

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
	 * @brief Make a bound relative to a magnitude.
	 *
	 * Two finite elements agree when the modulus of their difference is at
	 * most so many epsilons of the magnitude. The epsilon is that of the
	 * type of the element, or of its parts. An element with a part that is
	 * not finite has no such distance, and its parts agree as within 0
	 * units in the last place.
	 *
	 * This is the bound of an operation whose error analysis is relative to
	 * the terms it adds and not to their sum, which may cancel and lose
	 * every digit: the magnitude is that of the largest term.
	 *
	 * @param epsilons The greatest distance allowed.
	 * @param magnitude The magnitude, positive and finite.
	 * @return tolerance The tolerance.
	 * @throws std::invalid_argument If @p magnitude is not positive and
	 * finite.
	 */
	static tolerance make_within_magnitude(
		std::uint64_t epsilons,
		double magnitude
	);

	/**
	 * @brief Make a bound on the distance of each element, which a function
	 * works out from the inputs.
	 *
	 * The bound applies to each component of a floating point element: two
	 * finite components agree when their difference is at most the
	 * distance, and a component that is not finite on either side agrees as
	 * within 0 units in the last place. A distance of 0 compares bits, as an
	 * exact tolerance does. An infinite distance lets the element be
	 * anything: it is the bound of an element whose overflow depends on the
	 * order the operation takes its terms in.
	 *
	 * This is the bound of an operation whose error analysis depends on the
	 * values of the inputs that make up each element, such as a sum, whose
	 * error is relative to the sum of the moduli of its terms.
	 *
	 * @param distances Works out the distances, which are not negative.
	 * @return tolerance The tolerance.
	 * @throws std::invalid_argument If @p distances is empty.
	 */
	static tolerance make_within_distances(distance_function distances);

	/**
	 * @brief Make the same bound with the special values unspecified.
	 *
	 * Inside the view, a zero component agrees with a zero of either sign,
	 * and two floating point elements that each have a part that is not
	 * finite agree, whatever those parts are; everything else is compared
	 * under the bound. This is the bound of an operation whose reference
	 * gives these values by the path it takes, as Eigen's products give
	 * the sign of a sum of zeros and the class of a complex product of an
	 * infinity by the size and the strides of their operands.
	 *
	 * @return tolerance The tolerance.
	 * @throws std::invalid_argument If the bound is exact.
	 */
	tolerance with_unspecified_special_values() const;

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
	 * @brief Check whether the bound is relative to a magnitude.
	 *
	 * @return true Finite elements are compared by the modulus of their
	 * difference.
	 * @return false Otherwise.
	 */
	bool is_relative_to_magnitude() const noexcept;

	/**
	 * @brief Check whether the bound is a distance per element.
	 *
	 * @return true Components are compared to the distance of their
	 * element.
	 * @return false Otherwise.
	 */
	bool is_within_distances() const noexcept;

	/**
	 * @brief Check whether the special values are unspecified.
	 *
	 * @return true Zeros agree whatever their signs, and elements with a
	 * part that is not finite agree with each other.
	 * @return false Otherwise.
	 */
	bool has_unspecified_special_values() const noexcept;

	/**
	 * @brief Get the bound in units in the last place.
	 *
	 * @return std::uint64_t The greatest distance allowed.
	 * @pre The tolerance is a bound in units in the last place.
	 */
	std::uint64_t get_ulps() const noexcept;

	/**
	 * @brief Get the bound in epsilons of the modulus or of the magnitude.
	 *
	 * @return std::uint64_t The greatest distance allowed.
	 * @pre The tolerance is relative to the modulus or to a magnitude.
	 */
	std::uint64_t get_epsilons() const noexcept;

	/**
	 * @brief Get the magnitude the bound is relative to.
	 *
	 * @return double The magnitude.
	 * @pre The tolerance is relative to a magnitude.
	 */
	double get_magnitude() const noexcept;

	/**
	 * @brief Work out the distance allowed to each element of the output.
	 *
	 * @param inputs The inputs of the case, as the operation took them.
	 * @return std::vector<double> One distance per element of the output,
	 * in row-major order.
	 * @pre The bound is a distance per element.
	 */
	std::vector<double> measure_distances(
		span<const const_array_ref> inputs
	) const;

	/**
	 * @brief Describe the tolerance, as "exact", "within 3 ULP",
	 * "within 3 epsilons of the modulus", "within 3 epsilons of 2.5" or
	 * "within a distance per element", followed by ", with the special
	 * values unspecified" where they are.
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
		magnitude,
		distances,
	};

	kind m_kind;
	std::uint64_t m_bound;
	double m_magnitude;
	distance_function m_distances;
	bool m_has_unspecified_special_values;

	tolerance(
		kind bound_kind,
		std::uint64_t bound,
		double magnitude,
		distance_function distances = distance_function()
	) noexcept;
};

} // namespace cuda
} // namespace rexlib
