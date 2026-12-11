// SPDX-License-Identifier: GPL-3.0-only

#include "value_domain.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <sstream>
#include <stdexcept>

namespace rexlib
{
namespace cuda
{

namespace
{

/// The interval of an integer type narrower than 64 bits.
template <typename T>
value_domain make_integer_range()
{
	return value_domain(
		static_cast<double>(std::numeric_limits<T>::lowest()),
		static_cast<double>(std::numeric_limits<T>::max())
	);
}

/// The interval of a floating point type.
template <typename T>
value_domain make_floating_range()
{
	return value_domain(
		static_cast<double>(std::numeric_limits<T>::lowest()),
		static_cast<double>(std::numeric_limits<T>::max())
	);
}

} // anonymous namespace

value_domain::value_domain() noexcept
	: m_automatic(true)
	, m_notable(false)
	, m_whole(false)
	, m_nonzero(false)
	, m_low(0)
	, m_high(0)
{
}

value_domain::value_domain(double low, double high)
	: m_automatic(false)
	, m_notable(false)
	, m_whole(false)
	, m_nonzero(false)
	, m_low(low)
	, m_high(high)
{
	if (!std::isfinite(low) || !std::isfinite(high) || low > high)
	{
		std::ostringstream message;
		message << "value_domain: Expected finite bounds in order, got ["
			<< low << ", " << high << "].";
		throw std::invalid_argument(message.str());
	}
}

value_domain value_domain::make_type_range(numerical_type type)
{
	// The doubles nearest to the ends of the 64 bit integers, inside them.
	const double int64_low = -std::ldexp(1.0, 63);
	const double int64_high = std::ldexp(1.0, 63) - 1024.0;
	const double uint64_high = std::ldexp(1.0, 64) - 2048.0;
	// Largest finite half precision value.
	const double float16_high = 65504.0;

	switch (type)
	{
	case numerical_type::boolean:
		return value_domain(0.0, 1.0);
	case numerical_type::char8:
		return make_integer_range<char>();
	case numerical_type::int8:
		return make_integer_range<std::int8_t>();
	case numerical_type::uint8:
		return make_integer_range<std::uint8_t>();
	case numerical_type::int16:
		return make_integer_range<std::int16_t>();
	case numerical_type::uint16:
		return make_integer_range<std::uint16_t>();
	case numerical_type::int32:
		return make_integer_range<std::int32_t>();
	case numerical_type::uint32:
		return make_integer_range<std::uint32_t>();
	case numerical_type::int64:
		return value_domain(int64_low, int64_high);
	case numerical_type::uint64:
		return value_domain(0.0, uint64_high);
	case numerical_type::float16:
	case numerical_type::complex_float16:
		return value_domain(-float16_high, float16_high);
	case numerical_type::float32:
	case numerical_type::complex_float32:
		return make_floating_range<float>();
	case numerical_type::float64:
	case numerical_type::complex_float64:
		return make_floating_range<double>();
	default:
		throw std::invalid_argument(
			"value_domain::make_type_range: Expected an element type."
		);
	}
}

value_domain value_domain::make_notable() noexcept
{
	return value_domain(
		true,
		false,
		false,
		-std::numeric_limits<double>::infinity(),
		std::numeric_limits<double>::infinity()
	);
}

value_domain value_domain::make_whole_numbers(double low, double high)
{
	const value_domain interval(low, high);
	if (std::ceil(low) > std::floor(high))
	{
		throw std::invalid_argument(
			"value_domain::make_whole_numbers: The bounds hold no whole "
			"number."
		);
	}

	return value_domain(false, true, false, interval.m_low, interval.m_high);
}

value_domain value_domain::make_signs() noexcept
{
	return value_domain(false, true, true, -1.0, 1.0);
}

bool value_domain::is_automatic() const noexcept
{
	return m_automatic;
}

bool value_domain::is_notable() const noexcept
{
	return m_notable;
}

bool value_domain::is_whole() const noexcept
{
	return m_whole;
}

bool value_domain::is_nonzero() const noexcept
{
	return m_nonzero;
}

double value_domain::get_low() const noexcept
{
	return m_low;
}

double value_domain::get_high() const noexcept
{
	return m_high;
}

value_domain value_domain::intersect(const value_domain &other) const
{
	if (m_automatic)
	{
		return other;
	}
	if (other.m_automatic)
	{
		return *this;
	}

	const auto low = std::max(m_low, other.m_low);
	const auto high = std::min(m_high, other.m_high);
	if (low > high)
	{
		throw std::invalid_argument(
			"value_domain::intersect: The domains share no value."
		);
	}

	return value_domain(
		m_notable || other.m_notable,
		m_whole || other.m_whole,
		m_nonzero || other.m_nonzero,
		low,
		high
	);
}

std::string value_domain::describe() const
{
	if (m_automatic)
	{
		return "automatic";
	}
	if (m_notable && std::isinf(m_low) && std::isinf(m_high))
	{
		return "notable";
	}

	std::ostringstream result;
	result.precision(std::numeric_limits<double>::max_digits10);
	result << (
		m_notable ? "notable in [" :
		m_nonzero ? "nonzero whole in [" :
		m_whole ? "whole in [" :
		"["
	)
		<< m_low << ", " << m_high << "]";
	return result.str();
}

value_domain::value_domain(
	bool notable,
	bool whole,
	bool nonzero,
	double low,
	double high
) noexcept
	: m_automatic(false)
	, m_notable(notable)
	, m_whole(whole)
	, m_nonzero(nonzero)
	, m_low(low)
	, m_high(high)
{
}

} // namespace cuda
} // namespace rexlib
