// SPDX-License-Identifier: GPL-3.0-only

#include "value_drawer.hpp"

#include "notable_values.hpp"

#include <rexlib/core/dispatch/execution_context.hpp>
#include <rexlib/core/hardware/memory_resource_affinity.hpp>
#include <rexlib/core/ndarray/array_descriptor.hpp>
#include <rexlib/core/ndarray/array_ref.hpp>
#include <rexlib/core/ndarray/host_access.hpp>
#include <rexlib/functional/complex.hpp>
#include <rexlib/functional/creation.hpp>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>
#include <stdexcept>
#include <unordered_set>
#include <utility>
#include <vector>

namespace rexlib
{
namespace cuda
{

namespace
{

/// The least bound of an automatic interval of integers.
constexpr double minimum_integer_bound = 8.0;
/// The bound of an automatic interval of reals.
constexpr double real_bound = 8.0;
/// How many more values than drawn an interval of integers may hold for
/// all of them to be listed and permuted rather than drawn one by one.
constexpr std::uint64_t listing_factor = 4;

std::size_t count_elements(span<const std::size_t> extents) noexcept
{
	std::size_t result = 1;
	for (const auto extent : extents)
	{
		result *= extent;
	}

	return result;
}

/// A value in [0, count), every one as likely.
std::uint64_t draw_below(std::mt19937_64 &engine, std::uint64_t count)
{
	// The least output that keeps every value equally likely.
	const auto threshold =
		(std::numeric_limits<std::uint64_t>::max() - count + 1) % count;
	for (;;)
	{
		const auto value = engine();
		if (value >= threshold)
		{
			return value % count;
		}
	}
}

/// A value in [0, 1), from the 53 high bits of an output.
double draw_unit(std::mt19937_64 &engine)
{
	return std::ldexp(static_cast<double>(engine() >> 11), -53);
}

template <typename T>
void permute(std::vector<T> &values, std::mt19937_64 &engine)
{
	for (auto i = values.size(); i > 1; --i)
	{
		const auto j = static_cast<std::size_t>(draw_below(engine, i));
		std::swap(values[i - 1], values[j]);
	}
}

/// Values in [0, width], distinct while there are enough of them.
std::vector<std::uint64_t> draw_offsets(
	std::mt19937_64 &engine,
	std::uint64_t width,
	std::size_t count
)
{
	std::vector<std::uint64_t> result;
	result.reserve(count);
	if (count == 0)
	{
		return result;
	}

	if (width < listing_factor * count)
	{
		std::vector<std::uint64_t> all(width + 1);
		for (std::uint64_t i = 0; i <= width; ++i)
		{
			all[i] = i;
		}
		while (result.size() < count)
		{
			permute(all, engine);
			const auto taken = std::min(all.size(), count - result.size());
			result.insert(result.end(), all.begin(), all.begin() + taken);
		}
		return result;
	}

	std::unordered_set<std::uint64_t> seen;
	while (result.size() < count)
	{
		const auto value = draw_below(engine, width + 1);
		if (seen.insert(value).second)
		{
			result.push_back(value);
		}
	}

	return result;
}

/// The bits of an integer value, as the 64 bit integer of its type holds it.
std::uint64_t to_bits(double value, bool is_unsigned)
{
	if (is_unsigned)
	{
		return static_cast<std::uint64_t>(value);
	}

	return static_cast<std::uint64_t>(static_cast<std::int64_t>(value));
}

/// Convert a contiguous host array to a type, through a copy.
array convert(
	array drawn,
	numerical_type type,
	span<const std::size_t> extents,
	const execution_context &context
)
{
	if (drawn.get_descriptor().get_data_type() == type)
	{
		return drawn;
	}

	auto result = empty(
		make_contiguous_array_descriptor(extents, type),
		memory_resource_affinity::host,
		context
	);
	copy(drawn, context, &result);
	return result;
}

/// Write values into a contiguous host array of the same element size.
template <typename T>
void write(array &destination, const std::vector<T> &values)
{
	if (values.empty())
	{
		return;
	}

	std::memcpy(
		get_host_data(array_ref(destination)),
		values.data(),
		values.size() * sizeof(T)
	);
}

/// Make an array of a boolean, character or integer type from the bits of
/// 64 bit integers.
array make_integers(
	const std::vector<std::uint64_t> &values,
	numerical_type type,
	span<const std::size_t> extents,
	const execution_context &context
)
{
	auto drawn = empty(
		make_contiguous_array_descriptor(
			extents,
			type == numerical_type::uint64 ?
				numerical_type::uint64 :
				numerical_type::int64
		),
		memory_resource_affinity::host,
		context
	);
	write(drawn, values);
	return convert(std::move(drawn), type, extents, context);
}

/// Make an array of a floating point type from double precision values.
array make_reals(
	const std::vector<double> &values,
	numerical_type type,
	span<const std::size_t> extents,
	const execution_context &context
)
{
	auto drawn = empty(
		make_contiguous_array_descriptor(extents, numerical_type::float64),
		memory_resource_affinity::host,
		context
	);
	write(drawn, values);
	return convert(std::move(drawn), type, extents, context);
}

/// Make an array of a complex type from its two parts.
array make_complex(
	const array &real_part,
	const array &imaginary_part,
	numerical_type type,
	span<const std::size_t> extents,
	const execution_context &context
)
{
	auto result = empty(
		make_contiguous_array_descriptor(extents, type),
		memory_resource_affinity::host,
		context
	);

	auto real_view = real(result);
	copy(real_part, context, &real_view);
	auto imaginary_view = imag(result);
	copy(imaginary_part, context, &imaginary_view);

	return result;
}

/// The values of a list handed out over and over, each one held for a
/// number of elements.
template <typename T>
std::vector<T> repeat(
	const std::vector<T> &list,
	std::size_t count,
	std::size_t held
)
{
	if (list.empty() && count > 0)
	{
		throw std::invalid_argument(
			"value_drawer::draw: The domain holds no notable value."
		);
	}

	std::vector<T> result(count);
	for (std::size_t i = 0; i < count; ++i)
	{
		result[i] = list[(i / held) % list.size()];
	}

	return result;
}

/// Make the array of a notable domain.
array make_notable(
	numerical_type type,
	span<const std::size_t> extents,
	const value_domain &domain,
	const execution_context &context
)
{
	const auto count = count_elements(extents);
	switch (get_category(type))
	{
	case numerical_type_category::boolean:
	case numerical_type_category::character:
	case numerical_type_category::signed_integer:
	case numerical_type_category::unsigned_integer:
		return make_integers(
			repeat(list_notable_integers(type, domain), count, 1),
			type,
			extents,
			context
		);
	case numerical_type_category::floating_point:
		return make_reals(
			repeat(list_notable_reals(type, domain), count, 1),
			type,
			extents,
			context
		);
	case numerical_type_category::complex:
	{
		const auto parts = list_notable_reals(type, domain);
		const auto part_type = make_real(type);
		return make_complex(
			make_reals(
				repeat(parts, count, parts.size()),
				part_type,
				extents,
				context
			),
			make_reals(repeat(parts, count, 1), part_type, extents, context),
			type,
			extents,
			context
		);
	}
	default:
		throw std::invalid_argument(
			"value_drawer::draw: Expected an element type."
		);
	}
}

} // anonymous namespace

value_drawer::value_drawer(std::uint64_t seed)
	: m_engine(seed)
{
}

array value_drawer::draw(
	numerical_type type,
	span<const std::size_t> extents,
	const value_domain &domain,
	const execution_context &context
)
{
	if (domain.is_notable())
	{
		return make_notable(type, extents, domain, context);
	}

	switch (get_category(type))
	{
	case numerical_type_category::boolean:
	case numerical_type_category::character:
	case numerical_type_category::signed_integer:
	case numerical_type_category::unsigned_integer:
		return draw_integer(type, extents, domain, context);
	case numerical_type_category::floating_point:
		return draw_real(type, extents, domain, context);
	case numerical_type_category::complex:
		return draw_complex(type, extents, domain, context);
	default:
		throw std::invalid_argument(
			"value_drawer::draw: Expected an element type."
		);
	}
}

array value_drawer::draw_real(
	numerical_type type,
	span<const std::size_t> extents,
	const value_domain &domain,
	const execution_context &context
)
{
	const auto range = value_domain::make_type_range(type);
	const auto interval = domain.is_automatic() ?
		value_domain(-real_bound, real_bound).intersect(range) :
		domain.intersect(range);
	const bool is_whole = interval.is_whole();
	const auto low =
		is_whole ? std::ceil(interval.get_low()) : interval.get_low();
	const auto high =
		is_whole ? std::floor(interval.get_high()) : interval.get_high();
	// Without zero, the whole numbers are counted as if zero were not
	// among them.
	const bool skips_zero = interval.is_nonzero() && low <= 0.0 && high >= 0.0;
	if (low > high || (skips_zero && low == high))
	{
		throw std::invalid_argument(
			"value_drawer::draw: The domain holds no whole number."
		);
	}

	const auto count = count_elements(extents);
	std::vector<double> values(count);
	for (std::size_t i = 0; i < count; ++i)
	{
		const auto t =
			(static_cast<double>(i) + draw_unit(m_engine)) /
			static_cast<double>(count);
		if (skips_zero)
		{
			const auto choices = high - low;
			const auto value = low + std::min(std::floor(t * choices), choices - 1.0);
			values[i] = value >= 0.0 ? value + 1.0 : value;
			continue;
		}
		const auto value = low * (1.0 - t) + high * t;
		values[i] = std::clamp(is_whole ? std::round(value) : value, low, high);
	}
	permute(values, m_engine);

	return make_reals(values, type, extents, context);
}

array value_drawer::draw_integer(
	numerical_type type,
	span<const std::size_t> extents,
	const value_domain &domain,
	const execution_context &context
)
{
	const auto count = count_elements(extents);
	const auto range = value_domain::make_type_range(type);
	const bool is_unsigned = range.get_low() == 0.0;

	auto interval = domain;
	if (domain.is_automatic())
	{
		const auto bound = std::max(
			minimum_integer_bound,
			std::ceil(static_cast<double>(count) / 2.0)
		);
		interval = is_unsigned ?
			value_domain(0.0, 2.0 * bound) :
			value_domain(-bound, bound);
	}
	interval = interval.intersect(range);

	const auto low = std::ceil(interval.get_low());
	const auto high = std::floor(interval.get_high());
	if (low > high)
	{
		throw std::invalid_argument(
			"value_drawer::draw: The domain holds no integer."
		);
	}

	// Without zero, the offsets skip the one zero would have.
	const bool skips_zero = interval.is_nonzero() && low <= 0.0 && high >= 0.0;
	if (skips_zero && low == high)
	{
		throw std::invalid_argument(
			"value_drawer::draw: The domain holds no integer but zero."
		);
	}
	const auto base = to_bits(low, is_unsigned);
	const auto zero = to_bits(0.0, is_unsigned) - base;
	const auto width =
		to_bits(high, is_unsigned) - base - (skips_zero ? 1 : 0);
	auto values = draw_offsets(m_engine, width, count);
	for (auto &value : values)
	{
		value += base + (skips_zero && value >= zero ? 1 : 0);
	}

	return make_integers(values, type, extents, context);
}

array value_drawer::draw_complex(
	numerical_type type,
	span<const std::size_t> extents,
	const value_domain &domain,
	const execution_context &context
)
{
	const auto component_type = make_real(type);
	const auto real_part = draw_real(component_type, extents, domain, context);
	const auto imaginary_part =
		draw_real(component_type, extents, domain, context);

	return make_complex(real_part, imaginary_part, type, extents, context);
}

} // namespace cuda
} // namespace rexlib
