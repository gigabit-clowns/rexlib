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
 * NaN agree, a NaN agrees with nothing else, an infinity only with itself,
 * and two finite values when as many representable values or fewer lie
 * between them, `-0` and `0` being none apart. Integers, booleans and
 * characters always agree exactly.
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
	 * @brief Check whether agreement is exact.
	 *
	 * @return true Bits are compared.
	 * @return false Floating point components are compared to a bound.
	 */
	bool is_exact() const noexcept;

	/**
	 * @brief Get the bound in units in the last place.
	 *
	 * @return std::uint64_t The greatest distance allowed.
	 * @pre The tolerance is not exact.
	 */
	std::uint64_t get_ulps() const noexcept;

	/**
	 * @brief Describe the tolerance, as "exact" or "within 3 ULP".
	 *
	 * @return std::string The description.
	 */
	std::string describe() const;

private:
	bool m_exact;
	std::uint64_t m_ulps;

	tolerance(bool exact, std::uint64_t ulps) noexcept;
};

} // namespace cuda
} // namespace rexlib
