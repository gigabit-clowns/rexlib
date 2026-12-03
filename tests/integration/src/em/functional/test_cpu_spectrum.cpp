// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <rexlib/em/functional/spectrum.hpp>

#include "../../functional/fixtures/cpu_execution_context_fixture.hpp"

#include <rexlib/core/hardware/memory_resource_affinity.hpp>
#include <rexlib/core/layout/dynamic_subscript.hpp>
#include <rexlib/core/layout/slice.hpp>
#include <rexlib/core/numerical/numerical_type_traits.hpp>
#include <rexlib/functional/creation.hpp>
#include <rexlib/functional/view.hpp>

#include <array>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <vector>

using namespace rexlib;

namespace
{

using extent_list_type = std::vector<std::size_t>;

std::size_t count_of(const extent_list_type &extents)
{
	std::size_t result = 1;
	for (const auto extent : extents)
	{
		result *= extent;
	}
	return result;
}

/**
 * @brief The extents of the half spectrum of a signal of n samples along
 * each of its axes.
 */
extent_list_type half_spectrum_extents(std::size_t rank, std::size_t n)
{
	extent_list_type extents(rank, n);
	extents.back() = n / 2 + 1;
	return extents;
}

/**
 * @brief The shell of the element at a row-major position of a half
 * spectrum of extent n.
 */
std::size_t shell_of(
	std::size_t position,
	const extent_list_type &extents,
	std::size_t n
)
{
	const auto column = static_cast<double>(position % extents.back());
	position /= extents.back();

	auto squared_radius = column * column;
	for (std::size_t axis = extents.size() - 1; axis-- > 0;)
	{
		const auto index = position % n;
		position /= n;
		const auto frequency = index < (n + 1) / 2
			? static_cast<double>(index)
			: static_cast<double>(index) - static_cast<double>(n);
		squared_radius += frequency * frequency;
	}

	return static_cast<std::size_t>(
		std::floor(std::sqrt(squared_radius) + 0.5)
	);
}

/**
 * @brief The mean of each shell of a half spectrum over the full spectrum
 * it stands for.
 */
std::vector<double> reference_average(
	const std::vector<double> &spectrum,
	const extent_list_type &extents,
	std::size_t n
)
{
	const auto shell_count = n / 2 + 1;
	std::vector<double> sums(shell_count);
	std::vector<double> counts(shell_count);
	for (std::size_t position = 0; position < spectrum.size(); ++position)
	{
		const auto shell = shell_of(position, extents, n);
		if (shell >= shell_count)
		{
			continue;
		}

		const auto column = position % extents.back();
		const bool own_opposite = column == 0 || 2 * column == n;
		const auto multiplicity = own_opposite ? 1.0 : 2.0;
		sums[shell] += multiplicity * spectrum[position];
		counts[shell] += multiplicity;
	}

	for (std::size_t shell = 0; shell < shell_count; ++shell)
	{
		sums[shell] /= counts[shell];
	}
	return sums;
}

std::vector<double> make_values(std::size_t count)
{
	std::vector<double> values(count);
	for (std::size_t i = 0; i < count; ++i)
	{
		values[i] = 0.5 + static_cast<double>((i * 2654435761U) % 997) / 32.0;
	}
	return values;
}

class spectrum_fixture
	: public cpu_execution_context_fixture
{
protected:
	using average_function = array (*)(
		const_array_ref,
		const execution_context&,
		array*
	);

	using spectrum_function = array (*)(
		const_array_ref,
		std::size_t,
		const execution_context&,
		array*
	);

	template <typename T>
	array make_array(
		const extent_list_type &extents,
		const std::vector<double> &values
	) const
	{
		auto result = empty(
			make_descriptor(extents, numerical_type_of<T>::value),
			memory_resource_affinity::device,
			context
		);
		auto *data = static_cast<T*>(result.get_storage()->get_host_ptr());
		for (std::size_t i = 0; i < values.size(); ++i)
		{
			data[i] = static_cast<T>(values[i]);
		}
		return result;
	}

	template <typename T>
	std::vector<double> read(const array &values) const
	{
		extent_list_type extents;
		values.get_descriptor().get_layout().get_extents(extents);
		const auto host = read_host<T>(values, count_of(extents));
		return std::vector<double>(host.begin(), host.end());
	}

	static average_function average_of(std::size_t rank)
	{
		return rank == 2
			? &em::half_spectrum_radial_average_2d
			: &em::half_spectrum_radial_average_3d;
	}

	static spectrum_function spectrum_of(std::size_t rank)
	{
		return rank == 2
			? &em::radial_half_spectrum_2d
			: &em::radial_half_spectrum_3d;
	}
};

} // anonymous namespace

TEST_CASE_METHOD(
	spectrum_fixture,
	"half_spectrum_radial_average should average every shell of every half "
	"spectrum of a batch",
	"[em_spectrum][cpu]"
)
{
	const auto rank = GENERATE(as<std::size_t>(), 2, 3);
	const auto n = GENERATE(as<std::size_t>(), 1, 8, 7);
	const auto core = half_spectrum_extents(rank, n);
	const auto shell_count = n / 2 + 1;
	auto extents = core;
	extents.insert(extents.begin(), 3);
	const auto values = make_values(count_of(extents));

	const auto average = average_of(rank)(
		make_array<double>(extents, values), context, nullptr
	);

	extent_list_type average_extents;
	average.get_descriptor().get_layout().get_extents(average_extents);
	REQUIRE( average_extents == extent_list_type{ 3, shell_count } );

	const auto result = read<double>(average);
	const auto core_count = count_of(core);
	for (std::size_t element = 0; element < 3; ++element)
	{
		const std::vector<double> spectrum(
			values.begin() + static_cast<std::ptrdiff_t>(element * core_count),
			values.begin() +
				static_cast<std::ptrdiff_t>((element + 1) * core_count)
		);
		const auto expected = reference_average(spectrum, core, n);
		for (std::size_t shell = 0; shell < shell_count; ++shell)
		{
			INFO( "rank " << rank << ", n " << n << ", shell " << shell );
			const auto value = result[element * shell_count + shell];
			CHECK( std::abs(value - expected[shell]) < 1e-12 );
		}
	}
}

TEST_CASE_METHOD(
	spectrum_fixture,
	"half_spectrum_radial_average should average in float32, into the "
	"output it is given",
	"[em_spectrum][cpu]"
)
{
	const auto rank = GENERATE(as<std::size_t>(), 2, 3);
	const std::size_t n = 12;
	const auto extents = half_spectrum_extents(rank, n);
	const auto values = make_values(count_of(extents));
	auto out = make_array<float>({ 7 }, std::vector<double>(7, -1.0));

	const auto average = average_of(rank)(
		make_array<float>(extents, values), context, &out
	);

	CHECK( average.get_storage() == out.get_storage() );
	CHECK(
		average.get_descriptor().get_data_type() == numerical_type::float32
	);

	const auto result = read<float>(out);
	const auto expected = reference_average(values, extents, n);
	for (std::size_t shell = 0; shell < 7; ++shell)
	{
		CHECK( std::abs(result[shell] - expected[shell]) < 1e-4 );
	}
}

TEST_CASE_METHOD(
	spectrum_fixture,
	"half_spectrum_radial_average_3d should average a view of every other "
	"element of a larger array",
	"[em_spectrum][cpu]"
)
{
	const std::size_t n = 6;
	const extent_list_type extents = { 6, 6, 4 };
	const auto values = make_values(count_of(extents));

	// The half spectrum takes every other row and column of the array.
	const extent_list_type wide = { 6, 12, 8 };
	std::vector<double> spread(count_of(wide), -100.0);
	for (std::size_t position = 0; position < values.size(); ++position)
	{
		const auto z = position / 24;
		const auto y = position / 4 % 6;
		const auto x = position % 4;
		spread[(z * 12 + 2 * y) * 8 + 2 * x] = values[position];
	}
	auto whole = make_array<double>(wide, spread);
	const std::array<dynamic_subscript, 3> subscripts = {{
		slice(0, 6, 1), slice(0, 6, 2), slice(0, 4, 2)
	}};

	const auto average = em::half_spectrum_radial_average_3d(
		subarray(whole, make_span(subscripts)), context
	);

	const auto result = read<double>(average);
	const auto expected = reference_average(values, extents, n);
	REQUIRE( result.size() == expected.size() );
	for (std::size_t shell = 0; shell < expected.size(); ++shell)
	{
		CHECK( std::abs(result[shell] - expected[shell]) < 1e-12 );
	}
}

TEST_CASE_METHOD(
	spectrum_fixture,
	"half_spectrum_radial_average_3d should average a volume large enough "
	"to be spread over the threads",
	"[em_spectrum][cpu]"
)
{
	const std::size_t n = 64;
	const auto extents = half_spectrum_extents(3, n);
	const auto values = make_values(count_of(extents));

	const auto result = read<double>(
		em::half_spectrum_radial_average_3d(
			make_array<double>(extents, values), context
		)
	);

	const auto expected = reference_average(values, extents, n);
	REQUIRE( result.size() == expected.size() );
	for (std::size_t shell = 0; shell < expected.size(); ++shell)
	{
		CHECK( std::abs(result[shell] - expected[shell]) < 1e-11 );
	}
}

TEST_CASE_METHOD(
	spectrum_fixture,
	"half_spectrum_radial_average should reject a half spectrum that is "
	"not that of a square image or a cubic volume",
	"[em_spectrum][cpu]"
)
{
	CHECK_THROWS_AS(
		em::half_spectrum_radial_average_2d(
			make_array<float>({ 8, 8 }, {}), context
		),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		em::half_spectrum_radial_average_3d(
			make_array<float>({ 8, 6, 5 }, {}), context
		),
		std::invalid_argument
	);
}

TEST_CASE_METHOD(
	spectrum_fixture,
	"radial_half_spectrum should give every element the value of its "
	"shell, and 0 beyond the last shell",
	"[em_spectrum][cpu]"
)
{
	const auto rank = GENERATE(as<std::size_t>(), 2, 3);
	const auto n = GENERATE(as<std::size_t>(), 1, 8, 7);
	const auto core = half_spectrum_extents(rank, n);
	const auto shell_count = n / 2 + 1;

	// Two profiles: the shell s holds 1 + s in the first and 101 + s in the
	// second.
	std::vector<double> profiles(2 * shell_count);
	for (std::size_t i = 0; i < profiles.size(); ++i)
	{
		const auto shell = i % shell_count;
		const auto element = i / shell_count;
		profiles[i] = static_cast<double>(1 + shell + 100 * element);
	}

	const auto spectrum = spectrum_of(rank)(
		make_array<double>({ 2, shell_count }, profiles), n, context, nullptr
	);

	auto expected_extents = core;
	expected_extents.insert(expected_extents.begin(), 2);
	extent_list_type extents;
	spectrum.get_descriptor().get_layout().get_extents(extents);
	REQUIRE( extents == expected_extents );

	const auto result = read<double>(spectrum);
	const auto core_count = count_of(core);
	for (std::size_t i = 0; i < result.size(); ++i)
	{
		const auto shell = shell_of(i % core_count, core, n);
		const auto expected = shell < shell_count
			? profiles[i / core_count * shell_count + shell]
			: 0.0;
		INFO( "rank " << rank << ", n " << n << ", element " << i );
		CHECK( result[i] == expected );
	}
}

TEST_CASE_METHOD(
	spectrum_fixture,
	"radial_half_spectrum should write float32 into the output it is given",
	"[em_spectrum][cpu]"
)
{
	const auto rank = GENERATE(as<std::size_t>(), 2, 3);
	const std::size_t n = 10;
	const auto extents = half_spectrum_extents(rank, n);
	const std::vector<double> profile = { 6, 5, 4, 3, 2, 1 };
	auto out = make_array<float>(
		extents, std::vector<double>(count_of(extents), -1.0)
	);

	const auto spectrum = spectrum_of(rank)(
		make_array<float>({ 6 }, profile), n, context, &out
	);

	CHECK( spectrum.get_storage() == out.get_storage() );

	const auto result = read<float>(out);
	for (std::size_t i = 0; i < result.size(); ++i)
	{
		const auto shell = shell_of(i, extents, n);
		const auto expected = shell < 6 ? profile[shell] : 0.0;
		CHECK( result[i] == expected );
	}
}

TEST_CASE_METHOD(
	spectrum_fixture,
	"radial_half_spectrum should reject a profile that does not hold a "
	"value per shell of the extent",
	"[em_spectrum][cpu]"
)
{
	CHECK_THROWS_AS(
		em::radial_half_spectrum_2d(make_array<float>({ 4 }, {}), 8, context),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		em::radial_half_spectrum_3d(make_array<float>({ 5 }, {}), 0, context),
		std::invalid_argument
	);
}

TEST_CASE_METHOD(
	spectrum_fixture,
	"half_spectrum_radial_average should recover the profile "
	"radial_half_spectrum spreads",
	"[em_spectrum][cpu]"
)
{
	const auto rank = GENERATE(as<std::size_t>(), 2, 3);
	const auto n = GENERATE(as<std::size_t>(), 16, 15);
	const auto shell_count = n / 2 + 1;
	const auto profile = make_values(shell_count);

	const auto spectrum = spectrum_of(rank)(
		make_array<double>({ shell_count }, profile), n, context, nullptr
	);
	const auto average = read<double>(
		average_of(rank)(spectrum, context, nullptr)
	);

	REQUIRE( average.size() == shell_count );
	for (std::size_t shell = 0; shell < shell_count; ++shell)
	{
		CHECK( std::abs(average[shell] - profile[shell]) < 1e-12 );
	}
}
