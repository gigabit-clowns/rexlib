// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <backends/cpu/em/skeletons/central_slice/slice_disc.hpp>
#include <rexlib/backends/portable/em/programs/projection/slice_shell.hpp> // editorconfig-checker-disable-line

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>

using namespace rexlib::cpu;

namespace
{

std::ptrdiff_t frequency_of(std::size_t row, std::size_t n)
{
	return row < (n + 1) / 2
		? static_cast<std::ptrdiff_t>(row)
		: static_cast<std::ptrdiff_t>(row) - static_cast<std::ptrdiff_t>(n);
}

std::ptrdiff_t shell_of(std::ptrdiff_t k_x, std::ptrdiff_t k_y)
{
	const auto norm = std::sqrt(static_cast<double>(k_x * k_x + k_y * k_y));
	return static_cast<std::ptrdiff_t>(std::floor(norm + 0.5));
}

/**
 * @brief Whether a frequency of a slice of extent n is within a last shell
 * and is not a Nyquist frequency.
 */
bool is_within(
	std::ptrdiff_t k_x,
	std::ptrdiff_t k_y,
	std::size_t n,
	std::ptrdiff_t last_shell
)
{
	const auto half = static_cast<std::ptrdiff_t>(n / 2);
	if (n % 2 == 0 && (k_x == half || std::abs(k_y) == half))
	{
		return false;
	}

	return shell_of(k_x, k_y) <= last_shell;
}

} // anonymous namespace

TEST_CASE(
	"slice_disc should keep the extent and the last shell it was given",
	"[slice_disc]"
)
{
	const slice_disc disc(8, 3);

	CHECK( disc.get_extent() == 8 );
	CHECK( disc.get_last_shell() == 3 );
}

TEST_CASE(
	"slice_disc should give the rows the signed frequencies of a half "
	"spectrum",
	"[slice_disc]"
)
{
	const slice_disc even(8, 4);
	const slice_disc odd(7, 3);

	CHECK( even.get_frequency(0) == 0 );
	CHECK( even.get_frequency(3) == 3 );
	CHECK( even.get_frequency(4) == -4 );
	CHECK( even.get_frequency(7) == -1 );
	CHECK( odd.get_frequency(3) == 3 );
	CHECK( odd.get_frequency(4) == -3 );
	CHECK( odd.get_frequency(6) == -1 );
}

TEST_CASE(
	"slice_disc should hold in every row the run of samples within the "
	"last shell, without the Nyquist frequencies of an even extent",
	"[slice_disc]"
)
{
	const auto n = GENERATE(as<std::size_t>(), 1, 2, 7, 8, 9, 16);
	const auto last_shell = GENERATE_COPY(
		as<std::ptrdiff_t>(),
		0,
		1,
		2,
		static_cast<std::ptrdiff_t>(n / 2) - 1,
		static_cast<std::ptrdiff_t>(n / 2),
		static_cast<std::ptrdiff_t>(n / 2) + 3
	);
	const auto h = n / 2 + 1;

	const slice_disc disc(n, last_shell);

	for (std::size_t row = 0; row < n; ++row)
	{
		const auto k_y = frequency_of(row, n);
		std::ptrdiff_t expected = 0;
		while (
			expected < static_cast<std::ptrdiff_t>(h) &&
			is_within(expected, k_y, n, last_shell)
		)
		{
			++expected;
		}
		INFO( "n " << n << " last shell " << last_shell << " row " << row );
		CHECK( disc.get_column_count(row) == expected );
		for (auto k_x = expected; k_x < static_cast<std::ptrdiff_t>(h); ++k_x)
		{
			CHECK_FALSE( is_within(k_x, k_y, n, last_shell) );
		}
	}
}

TEST_CASE(
	"slice_disc should be empty when the last shell is negative",
	"[slice_disc]"
)
{
	const auto n = GENERATE(as<std::size_t>(), 7, 8);

	const slice_disc disc(n, -1);

	for (std::size_t row = 0; row < n; ++row)
	{
		CHECK( disc.get_column_count(row) == 0 );
	}
}

TEST_CASE(
	"slice_disc should hold the frequencies to which get_slice_shell gives "
	"a shell up to the last one, for every last shell the radial weights "
	"of a slice can have",
	"[slice_disc]"
)
{
	for (std::size_t n = 1; n <= 66; ++n)
	{
		const auto h = static_cast<std::ptrdiff_t>(n / 2 + 1);
		// find_last_shell reads the n / 2 + 1 shells of a slice.
		const auto highest = static_cast<std::ptrdiff_t>(n / 2);
		for (
			std::ptrdiff_t last_shell = -1;
			last_shell <= highest;
			++last_shell
		)
		{
			const slice_disc disc(n, last_shell);
			for (std::size_t row = 0; row < n; ++row)
			{
				const auto k_y = disc.get_frequency(row);
				const auto count = disc.get_column_count(row);
				for (std::ptrdiff_t k_x = 0; k_x < h; ++k_x)
				{
					const auto shell = rexlib::portable::get_slice_shell(
						static_cast<std::int32_t>(n),
						static_cast<std::int32_t>(k_x),
						static_cast<std::int32_t>(k_y)
					);
					const auto held = shell >= 0 && shell <= last_shell;
					INFO(
						"n " << n << " last shell " << last_shell <<
						" k " << k_x << " " << k_y
					);
					REQUIRE( (k_x < count) == held );
				}
			}
		}
	}
}
