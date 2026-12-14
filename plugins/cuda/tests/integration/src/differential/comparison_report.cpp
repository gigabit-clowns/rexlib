// SPDX-License-Identifier: GPL-3.0-only

#include "comparison_report.hpp"

#include <rexlib/core/numerical/fixed_width_float.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <iomanip>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace rexlib
{
namespace cuda
{

namespace
{

/// How many differences a report describes one by one.
constexpr std::size_t example_count = 8;

/// The distance of two components no number of units in the last place
/// separates, such as a NaN and a number.
constexpr auto incomparable = std::numeric_limits<std::uint64_t>::max();

/// The bits of a floating point component of a width in bytes.
std::uint64_t read_bits(const unsigned char *data, std::size_t size) noexcept
{
	switch (size)
	{
	case 2:
	{
		std::uint16_t bits = 0;
		std::memcpy(&bits, data, sizeof(bits));
		return bits;
	}
	case 4:
	{
		std::uint32_t bits = 0;
		std::memcpy(&bits, data, sizeof(bits));
		return bits;
	}
	default:
	{
		std::uint64_t bits = 0;
		std::memcpy(&bits, data, sizeof(bits));
		return bits;
	}
	}
}

template <typename T>
T read_value(const unsigned char *data) noexcept
{
	T value{};
	std::memcpy(&value, data, sizeof(T));
	return value;
}

/// The value of a component of a floating point type.
double read_component(numerical_type type, const unsigned char *data) noexcept
{
	switch (type)
	{
	case numerical_type::float16:
		return static_cast<float>(read_value<float16_t>(data));
	case numerical_type::float32:
		return read_value<float>(data);
	default:
		return read_value<double>(data);
	}
}

/// The epsilon of a floating point type.
double get_epsilon(numerical_type type) noexcept
{
	switch (type)
	{
	case numerical_type::float16:
		return std::ldexp(1.0, -10);
	case numerical_type::float32:
		return std::numeric_limits<float>::epsilon();
	default:
		return std::numeric_limits<double>::epsilon();
	}
}

/// The smallest normal value of a floating point type.
double get_smallest_normal(numerical_type type) noexcept
{
	switch (type)
	{
	case numerical_type::float16:
		return std::ldexp(1.0, -14);
	case numerical_type::float32:
		return std::numeric_limits<float>::min();
	default:
		return std::numeric_limits<double>::min();
	}
}

std::size_t get_mantissa_bits(std::size_t size) noexcept
{
	switch (size)
	{
	case 2:
		return 10;
	case 4:
		return 23;
	default:
		return 52;
	}
}

std::uint64_t get_sign_mask(std::size_t size) noexcept
{
	return std::uint64_t(1) << (size * 8 - 1);
}

std::uint64_t get_exponent_mask(std::size_t size) noexcept
{
	const auto mantissa_bits = get_mantissa_bits(size);
	const auto exponent_bits = size * 8 - 1 - mantissa_bits;
	return ((std::uint64_t(1) << exponent_bits) - 1) << mantissa_bits;
}

bool is_nan(std::uint64_t bits, std::size_t size) noexcept
{
	const auto exponent = get_exponent_mask(size);
	const auto mantissa = (std::uint64_t(1) << get_mantissa_bits(size)) - 1;
	return (bits & exponent) == exponent && (bits & mantissa) != 0;
}

bool is_infinite(std::uint64_t bits, std::size_t size) noexcept
{
	const auto exponent = get_exponent_mask(size);
	const auto mantissa = (std::uint64_t(1) << get_mantissa_bits(size)) - 1;
	return (bits & exponent) == exponent && (bits & mantissa) == 0;
}

/// The number of representable values from one component to another,
/// neither a NaN: -0 and 0 are the same, and an infinity is the value after
/// the largest finite one, as it is in the encoding.
std::uint64_t count_ulps(
	std::uint64_t first,
	std::uint64_t second,
	std::size_t size
) noexcept
{
	const auto sign = get_sign_mask(size);
	const auto first_magnitude = first & ~sign;
	const auto second_magnitude = second & ~sign;
	if (first_magnitude == 0 && second_magnitude == 0)
	{
		return 0;
	}
	if ((first & sign) != (second & sign))
	{
		return first_magnitude + second_magnitude;
	}

	return first_magnitude > second_magnitude ?
		first_magnitude - second_magnitude :
		second_magnitude - first_magnitude;
}

/// Whether two floating point components agree, and their distance.
std::pair<bool, std::uint64_t> compare_component(
	const unsigned char *expected,
	const unsigned char *actual,
	std::size_t size,
	const tolerance &bound
)
{
	const auto expected_bits = read_bits(expected, size);
	const auto actual_bits = read_bits(actual, size);
	const bool expected_nan = is_nan(expected_bits, size);
	const bool actual_nan = is_nan(actual_bits, size);
	if (expected_nan || actual_nan)
	{
		return { expected_nan && actual_nan, incomparable };
	}

	const auto distance = count_ulps(expected_bits, actual_bits, size);
	const bool agree = bound.is_exact() ?
		expected_bits == actual_bits :
		distance <= bound.get_ulps();
	return { agree, distance };
}

bool is_floating(numerical_type type) noexcept
{
	const auto category = get_category(type);
	return
		category == numerical_type_category::floating_point ||
		category == numerical_type_category::complex;
}

/// Whether two complex elements each have a NaN part and an infinite one,
/// in the same places.
bool are_infinities_beside_nan(
	const unsigned char *expected,
	const unsigned char *actual,
	std::size_t component_size
) noexcept
{
	const std::array<std::uint64_t, 2> expected_bits = {
		read_bits(expected, component_size),
		read_bits(expected + component_size, component_size),
	};
	const std::array<std::uint64_t, 2> actual_bits = {
		read_bits(actual, component_size),
		read_bits(actual + component_size, component_size),
	};
	for (std::size_t part = 0; part < 2; ++part)
	{
		const auto other = 1 - part;
		const bool matches =
			is_nan(expected_bits[part], component_size) &&
			is_nan(actual_bits[part], component_size) &&
			is_infinite(expected_bits[other], component_size) &&
			is_infinite(actual_bits[other], component_size);
		if (matches)
		{
			return true;
		}
	}

	return false;
}

/// Whether two elements agree, and the greatest distance of their
/// components. Under a bound, two complex elements with a NaN part beside
/// an infinite one agree whatever the sign of the infinity.
std::pair<bool, std::uint64_t> compare_element(
	numerical_type type,
	const unsigned char *expected,
	const unsigned char *actual,
	const tolerance &bound
)
{
	const auto size = get_size(type);
	if (!is_floating(type))
	{
		return { std::memcmp(expected, actual, size) == 0, 0 };
	}

	const auto component_size = get_size(make_real(type));
	const bool agrees_as_infinity =
		!bound.is_exact() &&
		size > component_size &&
		are_infinities_beside_nan(expected, actual, component_size);
	if (agrees_as_infinity)
	{
		return { true, incomparable };
	}

	bool agree = true;
	std::uint64_t distance = 0;
	for (std::size_t offset = 0; offset < size; offset += component_size)
	{
		const auto result = compare_component(
			expected + offset,
			actual + offset,
			component_size,
			bound
		);
		agree = agree && result.first;
		distance = std::max(distance, result.second);
	}

	return { agree, distance };
}

/// Whether every component of a floating point element is finite.
bool is_finite(numerical_type type, const unsigned char *element) noexcept
{
	const auto size = get_size(type);
	const auto component_size = get_size(make_real(type));
	for (std::size_t offset = 0; offset < size; offset += component_size)
	{
		const auto bits = read_bits(element + offset, component_size);
		if (is_nan(bits, component_size) || is_infinite(bits, component_size))
		{
			return false;
		}
	}

	return true;
}

/// How many epsilons of what a bound is relative to the modulus of the
/// difference of two finite floating point elements is: of the magnitude
/// the bound names, or of the modulus of the expected element, which is
/// taken as at least the smallest normal value.
double measure_relative_distance(
	numerical_type type,
	const unsigned char *expected,
	const unsigned char *actual,
	const tolerance &bound
) noexcept
{
	const auto component_type = make_real(type);
	const auto component_size = get_size(component_type);
	const bool is_complex = get_size(type) > component_size;
	const std::array<double, 2> expected_parts = {
		read_component(component_type, expected),
		is_complex ?
			read_component(component_type, expected + component_size) :
			0.0,
	};
	const std::array<double, 2> actual_parts = {
		read_component(component_type, actual),
		is_complex ?
			read_component(component_type, actual + component_size) :
			0.0,
	};

	const auto largest = std::max(
		std::max(std::abs(expected_parts[0]), std::abs(expected_parts[1])),
		std::max(std::abs(actual_parts[0]), std::abs(actual_parts[1]))
	);
	if (largest == 0.0)
	{
		return 0.0;
	}

	// The parts are scaled by a power of two that takes the largest below
	// one, so that neither a difference nor a modulus overflows.
	int exponent = 0;
	std::frexp(largest, &exponent);
	const auto scale = [exponent] (double value)
	{
		return std::ldexp(value, -exponent);
	};
	const auto difference = std::hypot(
		scale(actual_parts[0]) - scale(expected_parts[0]),
		scale(actual_parts[1]) - scale(expected_parts[1])
	);
	const auto reference = bound.is_relative_to_magnitude() ?
		scale(bound.get_magnitude()) :
		std::max(
			std::hypot(scale(expected_parts[0]), scale(expected_parts[1])),
			scale(get_smallest_normal(component_type))
		);

	return difference / (get_epsilon(component_type) * reference);
}

/// How two elements compare: whether they agree and how far apart they
/// are, in the unit of the bound (epsilons of what it is relative to, or
/// the fraction of the distance of the element) or in units in the last
/// place.
struct element_comparison
{
	bool agree;
	bool is_relative;
	double relative;
	std::uint64_t ulps;
};

/// Compare two floating point elements under a bound on the distance of
/// each element: each component on its own, a component that is not finite
/// on either side as within 0 units in the last place.
element_comparison compare_within_distance(
	numerical_type type,
	const unsigned char *expected,
	const unsigned char *actual,
	double distance
)
{
	if (std::isinf(distance))
	{
		return { true, true, 0.0, incomparable };
	}
	if (distance == 0.0)
	{
		const auto result = compare_element(type, expected, actual, tolerance());
		return { result.first, false, 0.0, result.second };
	}

	const auto component_type = make_real(type);
	const auto component_size = get_size(component_type);
	const auto within_zero = tolerance::make_within_ulps(0);
	element_comparison result = { true, true, 0.0, incomparable };
	for (std::size_t offset = 0; offset < get_size(type);
		offset += component_size)
	{
		const auto expected_bits =
			read_bits(expected + offset, component_size);
		const auto actual_bits = read_bits(actual + offset, component_size);
		const bool is_finite_pair =
			!is_nan(expected_bits, component_size) &&
			!is_infinite(expected_bits, component_size) &&
			!is_nan(actual_bits, component_size) &&
			!is_infinite(actual_bits, component_size);
		if (!is_finite_pair)
		{
			const auto component = compare_component(
				expected + offset,
				actual + offset,
				component_size,
				within_zero
			);
			result.agree = result.agree && component.first;
			continue;
		}

		const auto difference = std::abs(
			read_component(component_type, actual + offset) -
			read_component(component_type, expected + offset)
		);
		result.agree = result.agree && difference <= distance;
		result.relative = std::max(result.relative, difference / distance);
	}

	return result;
}

/// A floating point element with every zero component made positive.
std::array<unsigned char, 16> make_zeros_positive(
	numerical_type type,
	const unsigned char *element
) noexcept
{
	const auto size = get_size(type);
	const auto component_size = get_size(make_real(type));
	const auto sign = get_sign_mask(component_size);
	std::array<unsigned char, 16> result = {};
	std::memcpy(result.data(), element, size);
	for (std::size_t offset = 0; offset < size; offset += component_size)
	{
		if ((read_bits(element + offset, component_size) & ~sign) == 0)
		{
			std::memset(result.data() + offset, 0, component_size);
		}
	}
	return result;
}

/// Compare two elements of the view under a bound. A bound relative to the
/// modulus or to a magnitude takes finite floating point elements whole;
/// with a part that is not finite, the element agrees as within 0 units in
/// the last place. A bound on the distance of each element takes the
/// distance of this one.
element_comparison compare_specified_in_view(
	numerical_type type,
	const unsigned char *expected,
	const unsigned char *actual,
	const tolerance &bound,
	double distance
)
{
	if (bound.is_within_distances() && is_floating(type))
	{
		return compare_within_distance(type, expected, actual, distance);
	}

	const bool is_relative =
		bound.is_relative_to_modulus() || bound.is_relative_to_magnitude();
	const bool by_epsilons =
		is_floating(type) &&
		is_relative &&
		is_finite(type, expected) &&
		is_finite(type, actual);
	if (by_epsilons)
	{
		const auto epsilons =
			measure_relative_distance(type, expected, actual, bound);
		const bool agree =
			epsilons <= static_cast<double>(bound.get_epsilons());
		return { agree, true, epsilons, incomparable };
	}

	const auto result = compare_element(
		type,
		expected,
		actual,
		is_relative || bound.is_within_distances() ?
			tolerance::make_within_ulps(0) :
			bound
	);
	return {
		result.first,
		false,
		0.0,
		is_floating(type) ? result.second : incomparable,
	};
}

/// Compare two elements of the view under a bound. With the special values
/// unspecified, two floating point elements that each have a part that is
/// not finite agree, and zero components are compared as positive.
element_comparison compare_in_view(
	numerical_type type,
	const unsigned char *expected,
	const unsigned char *actual,
	const tolerance &bound,
	double distance
)
{
	if (!bound.has_unspecified_special_values() || !is_floating(type))
	{
		return compare_specified_in_view(
			type,
			expected,
			actual,
			bound,
			distance
		);
	}
	if (!is_finite(type, expected) && !is_finite(type, actual))
	{
		return { true, false, 0.0, incomparable };
	}

	const auto positive_expected = make_zeros_positive(type, expected);
	const auto positive_actual = make_zeros_positive(type, actual);
	return compare_specified_in_view(
		type,
		positive_expected.data(),
		positive_actual.data(),
		bound,
		distance
	);
}

/// The unit a report words a relative distance in.
std::string describe_unit(const tolerance &bound)
{
	if (bound.is_within_distances())
	{
		return "of the distance allowed";
	}
	if (!bound.is_relative_to_magnitude())
	{
		return "epsilons of the modulus";
	}

	std::ostringstream result;
	result << "epsilons of " << bound.get_magnitude();
	return result.str();
}

void write_component(
	std::ostream &os,
	numerical_type type,
	const unsigned char *data
)
{
	const auto size = get_size(type);
	switch (type)
	{
	case numerical_type::float16:
		os << static_cast<float>(read_value<float16_t>(data));
		break;
	case numerical_type::float32:
		os << read_value<float>(data);
		break;
	default:
		os << read_value<double>(data);
		break;
	}
	os << " (0x" << std::hex << std::setw(static_cast<int>(size * 2))
		<< std::setfill('0') << read_bits(data, size) << std::dec
		<< std::setfill(' ') << ")";
}

void write_element(
	std::ostream &os,
	numerical_type type,
	const unsigned char *data
)
{
	os.precision(std::numeric_limits<double>::max_digits10);
	switch (type)
	{
	case numerical_type::boolean:
		os << (data[0] != 0 ? "true" : "false");
		break;
	case numerical_type::char8:
		os << static_cast<int>(read_value<char>(data));
		break;
	case numerical_type::int8:
		os << static_cast<int>(read_value<std::int8_t>(data));
		break;
	case numerical_type::uint8:
		os << static_cast<unsigned>(read_value<std::uint8_t>(data));
		break;
	case numerical_type::int16:
		os << read_value<std::int16_t>(data);
		break;
	case numerical_type::uint16:
		os << read_value<std::uint16_t>(data);
		break;
	case numerical_type::int32:
		os << read_value<std::int32_t>(data);
		break;
	case numerical_type::uint32:
		os << read_value<std::uint32_t>(data);
		break;
	case numerical_type::int64:
		os << read_value<std::int64_t>(data);
		break;
	case numerical_type::uint64:
		os << read_value<std::uint64_t>(data);
		break;
	case numerical_type::float16:
	case numerical_type::float32:
	case numerical_type::float64:
		write_component(os, type, data);
		break;
	default:
	{
		const auto component_type = make_real(type);
		os << "(";
		write_component(os, component_type, data);
		os << ", ";
		write_component(os, component_type, data + get_size(component_type));
		os << ")";
		break;
	}
	}
}

} // anonymous namespace

comparison_report::comparison_report(
	numerical_type type,
	const tolerance &bound,
	span<const unsigned char> expected,
	span<const unsigned char> actual,
	span<const std::size_t> view_positions,
	span<const double> distances
)
	: m_element_count(0)
	, m_difference_count(0)
	, m_worst_ulps(0)
	, m_worst_relative(0)
	, m_greatest_distance(0)
	, m_unit(describe_unit(bound))
{
	const auto size = get_size(type);
	if (expected.size() != actual.size() || expected.size() % size != 0)
	{
		throw std::invalid_argument(
			"comparison_report: Expected bases of equal size, of whole "
			"elements."
		);
	}
	m_element_count = expected.size() / size;
	const bool has_distances = bound.is_within_distances();
	if (distances.size() != (has_distances ? view_positions.size() : 0))
	{
		throw std::invalid_argument(
			"comparison_report: Expected a distance per element of the view "
			"under a bound on the distance of each element, and none "
			"otherwise."
		);
	}

	// The index in the view of each element of the base, or -1.
	std::vector<std::ptrdiff_t> view_indices(m_element_count, -1);
	for (std::size_t i = 0; i < view_positions.size(); ++i)
	{
		const auto position = view_positions[i];
		if (position >= m_element_count)
		{
			throw std::invalid_argument(
				"comparison_report: Expected view positions inside the base."
			);
		}
		if (view_indices[position] < 0)
		{
			view_indices[position] = static_cast<std::ptrdiff_t>(i);
		}
	}

	const tolerance exact;
	for (std::size_t element = 0; element < m_element_count; ++element)
	{
		const bool in_view = view_indices[element] >= 0;
		const auto *expected_element = expected.data() + element * size;
		const auto *actual_element = actual.data() + element * size;
		const auto result = compare_in_view(
			type,
			expected_element,
			actual_element,
			in_view ? bound : exact,
			in_view && has_distances ?
				distances[static_cast<std::size_t>(view_indices[element])] :
				0.0
		);
		const bool has_ulps = result.ulps != incomparable;
		if (in_view)
		{
			m_greatest_distance = std::max(
				m_greatest_distance,
				has_ulps ? static_cast<double>(result.ulps) : result.relative
			);
		}
		if (result.agree)
		{
			continue;
		}

		++m_difference_count;
		m_worst_relative = std::max(m_worst_relative, result.relative);
		if (in_view && has_ulps)
		{
			m_worst_ulps = std::max(m_worst_ulps, result.ulps);
		}
		if (m_examples.size() < example_count)
		{
			std::ostringstream example;
			if (in_view)
			{
				example << "view element " << view_indices[element];
			}
			else
			{
				example << "outside the view, base element " << element;
			}
			example << ": expected ";
			write_element(example, type, expected_element);
			example << ", got ";
			write_element(example, type, actual_element);
			if (result.is_relative)
			{
				example << ", " << result.relative << " " << m_unit
					<< " apart";
			}
			else if (has_ulps)
			{
				example << ", " << result.ulps << " ULP apart";
			}
			m_examples.push_back(example.str());
		}
	}
}

std::size_t comparison_report::get_element_count() const noexcept
{
	return m_element_count;
}

std::size_t comparison_report::get_difference_count() const noexcept
{
	return m_difference_count;
}

bool comparison_report::agrees() const noexcept
{
	return m_difference_count == 0;
}

std::uint64_t comparison_report::get_worst_ulps() const noexcept
{
	return m_worst_ulps;
}

double comparison_report::get_greatest_distance() const noexcept
{
	return m_greatest_distance;
}

std::string comparison_report::describe() const
{
	std::ostringstream result;
	if (agrees())
	{
		result << "all " << m_element_count << " elements agree";
		return result.str();
	}

	result << m_difference_count << " of " << m_element_count
		<< " elements differ";
	if (m_worst_ulps != 0)
	{
		result << ", the worst by " << m_worst_ulps << " ULP";
	}
	if (m_worst_relative != 0)
	{
		result << ", the worst by " << m_worst_relative << " " << m_unit;
	}
	for (const auto &example : m_examples)
	{
		result << "\n  " << example;
	}
	if (m_difference_count > m_examples.size())
	{
		result << "\n  ...";
	}

	return result.str();
}

} // namespace cuda
} // namespace rexlib
