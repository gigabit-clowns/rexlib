// SPDX-License-Identifier: GPL-3.0-only

#include "notable_values.hpp"

#include <cmath>
#include <limits>
#include <stdexcept>

namespace rexlib
{
namespace cuda
{

namespace
{

void check_notable(const value_domain &domain)
{
	if (domain.is_automatic() || !domain.is_notable())
	{
		throw std::invalid_argument(
			"notable values: Expected a notable domain."
		);
	}
}

/// Whether a 64 bit integer of a signedness lies inside the bounds of a
/// domain, compared as an integer.
bool holds(const value_domain &domain, std::uint64_t bits, bool is_unsigned)
{
	const double two_to_63 = std::ldexp(1.0, 63);
	const auto low = std::ceil(domain.get_low());
	const auto high = std::floor(domain.get_high());
	if (is_unsigned)
	{
		const bool above =
			low <= 0.0 ||
			(low < 2.0 * two_to_63 && bits >= static_cast<std::uint64_t>(low));
		const bool below =
			high >= 2.0 * two_to_63 ||
			(high >= 0.0 && bits <= static_cast<std::uint64_t>(high));
		return above && below;
	}

	const auto value = static_cast<std::int64_t>(bits);
	const bool above =
		low <= -two_to_63 ||
		(low < two_to_63 && value >= static_cast<std::int64_t>(low));
	const bool below =
		high >= two_to_63 ||
		(high >= -two_to_63 && value <= static_cast<std::int64_t>(high));
	return above && below;
}

/// The notable values of a signed type, as the bits of 64 bit integers.
template <typename T>
std::vector<std::uint64_t> list_signed()
{
	const auto to_bits = [] (std::int64_t value)
	{
		return static_cast<std::uint64_t>(value);
	};
	return {
		to_bits(std::numeric_limits<T>::lowest()),
		to_bits(-1),
		to_bits(0),
		to_bits(1),
		to_bits(std::numeric_limits<T>::max()),
	};
}

/// The notable values of an unsigned type.
template <typename T>
std::vector<std::uint64_t> list_unsigned()
{
	return { 0, 1, std::numeric_limits<T>::max() };
}

/// The notable values of a character, which is signed or not.
std::vector<std::uint64_t> list_character()
{
	return std::numeric_limits<char>::is_signed ?
		list_signed<char>() :
		list_unsigned<char>();
}

/// The notable values of a floating point type of a smallest subnormal
/// value, a smallest normal one and a largest finite one.
std::vector<double> list_floating(
	double subnormal,
	double normal,
	double largest
)
{
	const auto infinity = std::numeric_limits<double>::infinity();
	return {
		-infinity,
		-largest,
		-1.0,
		-normal,
		-subnormal,
		-0.0,
		0.0,
		subnormal,
		normal,
		1.0,
		largest,
		infinity,
		std::numeric_limits<double>::quiet_NaN(),
	};
}

template <typename T>
std::vector<double> list_floating()
{
	return list_floating(
		static_cast<double>(std::numeric_limits<T>::denorm_min()),
		static_cast<double>(std::numeric_limits<T>::min()),
		static_cast<double>(std::numeric_limits<T>::max())
	);
}

/// The notable values of a part of a complex element.
std::vector<double> list_complex_part()
{
	const auto infinity = std::numeric_limits<double>::infinity();
	return {
		-infinity,
		-1.0,
		-0.0,
		0.0,
		1.0,
		infinity,
		std::numeric_limits<double>::quiet_NaN(),
	};
}

} // anonymous namespace

std::vector<std::uint64_t> list_notable_integers(
	numerical_type type,
	const value_domain &domain
)
{
	check_notable(domain);

	std::vector<std::uint64_t> all;
	bool is_unsigned = true;
	switch (type)
	{
	case numerical_type::boolean:
		all = { 0, 1 };
		break;
	case numerical_type::char8:
		all = list_character();
		is_unsigned = !std::numeric_limits<char>::is_signed;
		break;
	case numerical_type::int8:
		all = list_signed<std::int8_t>();
		is_unsigned = false;
		break;
	case numerical_type::uint8:
		all = list_unsigned<std::uint8_t>();
		break;
	case numerical_type::int16:
		all = list_signed<std::int16_t>();
		is_unsigned = false;
		break;
	case numerical_type::uint16:
		all = list_unsigned<std::uint16_t>();
		break;
	case numerical_type::int32:
		all = list_signed<std::int32_t>();
		is_unsigned = false;
		break;
	case numerical_type::uint32:
		all = list_unsigned<std::uint32_t>();
		break;
	case numerical_type::int64:
		all = list_signed<std::int64_t>();
		is_unsigned = false;
		break;
	case numerical_type::uint64:
		all = list_unsigned<std::uint64_t>();
		break;
	default:
		throw std::invalid_argument(
			"list_notable_integers: Expected a boolean, character or "
			"integer type."
		);
	}

	std::vector<std::uint64_t> result;
	for (const auto bits : all)
	{
		if (holds(domain, bits, is_unsigned))
		{
			result.push_back(bits);
		}
	}

	return result;
}

std::vector<double> list_notable_reals(
	numerical_type type,
	const value_domain &domain
)
{
	check_notable(domain);

	std::vector<double> all;
	switch (type)
	{
	case numerical_type::float16:
		// The smallest subnormal, the smallest normal and the largest
		// finite half precision values.
		all = list_floating(std::ldexp(1.0, -24), std::ldexp(1.0, -14), 65504.0);
		break;
	case numerical_type::float32:
		all = list_floating<float>();
		break;
	case numerical_type::float64:
		all = list_floating<double>();
		break;
	case numerical_type::complex_float16:
	case numerical_type::complex_float32:
	case numerical_type::complex_float64:
		all = list_complex_part();
		break;
	default:
		throw std::invalid_argument(
			"list_notable_reals: Expected a floating point or complex type."
		);
	}

	const bool is_whole =
		std::isinf(domain.get_low()) && std::isinf(domain.get_high());
	std::vector<double> result;
	for (const auto value : all)
	{
		const bool is_inside = std::isnan(value) ?
			is_whole :
			value >= domain.get_low() && value <= domain.get_high();
		if (is_inside)
		{
			result.push_back(value);
		}
	}

	return result;
}

std::size_t count_notable_values(
	numerical_type type,
	const value_domain &domain
)
{
	switch (get_category(type))
	{
	case numerical_type_category::boolean:
	case numerical_type_category::character:
	case numerical_type_category::signed_integer:
	case numerical_type_category::unsigned_integer:
		return list_notable_integers(type, domain).size();
	case numerical_type_category::floating_point:
		return list_notable_reals(type, domain).size();
	case numerical_type_category::complex:
	{
		const auto parts = list_notable_reals(type, domain).size();
		return parts * parts;
	}
	default:
		throw std::invalid_argument(
			"count_notable_values: Expected an element type."
		);
	}
}

} // namespace cuda
} // namespace rexlib
