// SPDX-License-Identifier: GPL-3.0-only

#include "comparison_report.hpp"

#include <rexlib/core/numerical/fixed_width_float.hpp>

#include <algorithm>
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

/// The number of representable values from one finite component to
/// another, -0 and 0 being the same.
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
	if (is_infinite(expected_bits, size) || is_infinite(actual_bits, size))
	{
		return { expected_bits == actual_bits, incomparable };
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

/// Whether two elements agree, and the greatest distance of their
/// components.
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

template <typename T>
T read_value(const unsigned char *data) noexcept
{
	T value{};
	std::memcpy(&value, data, sizeof(T));
	return value;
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
	span<const std::size_t> view_positions
)
	: m_element_count(0)
	, m_difference_count(0)
	, m_worst_ulps(0)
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
		const auto result = compare_element(
			type,
			expected_element,
			actual_element,
			in_view ? bound : exact
		);
		if (result.first)
		{
			continue;
		}

		++m_difference_count;
		if (in_view && is_floating(type) && result.second != incomparable)
		{
			m_worst_ulps = std::max(m_worst_ulps, result.second);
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
			if (is_floating(type) && result.second != incomparable)
			{
				example << ", " << result.second << " ULP apart";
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
