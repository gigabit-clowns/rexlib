// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <em/skeletons/central_slice/slice_samples.hpp>

#include <rexlib/backends/portable/em/programs/projection/slice_shell.hpp>

#include <cstddef>
#include <cstdint>
#include <set>
#include <stdexcept>
#include <utility>

using namespace rexlib;

TEST_CASE(
	"slice_samples should list each frequency with a shell once, with its "
	"shell and its multiplicity",
	"[slice_samples]"
)
{
	const auto extent = GENERATE(
		std::size_t(1),
		std::size_t(2),
		std::size_t(3),
		std::size_t(8),
		std::size_t(9),
		std::size_t(32),
		std::size_t(33)
	);
	const auto n = static_cast<std::int32_t>(extent);

	const cuda::slice_samples samples(extent);

	std::set<std::pair<std::int32_t, std::int32_t>> listed;
	for (const auto &sample : samples.get_samples())
	{
		CHECK( sample.k_x >= 0 );
		CHECK(
			portable::get_slice_shell(n, sample.k_x, sample.k_y) ==
			static_cast<std::int32_t>(sample.shell)
		);
		CHECK( sample.multiplicity == (sample.k_x == 0 ? 1 : 2) );
		CHECK( listed.emplace(sample.k_x, sample.k_y).second );
	}

	std::size_t expected = 0;
	for (std::int32_t k_y = -(n / 2); k_y <= n / 2; ++k_y)
	{
		for (std::int32_t k_x = 0; k_x <= n / 2; ++k_x)
		{
			if (portable::get_slice_shell(n, k_x, k_y) >= 0)
			{
				++expected;
				CHECK( listed.count(std::make_pair(k_x, k_y)) == 1 );
			}
		}
	}
	CHECK( listed.size() == expected );
	CHECK( cuda::count_slice_samples(extent) == expected );
}

TEST_CASE(
	"slice_samples should sort the samples by shell, then by k_y and then by "
	"k_x, and tell where each shell ends",
	"[slice_samples]"
)
{
	const auto extent = GENERATE(std::size_t(1), std::size_t(16), std::size_t(17));

	const cuda::slice_samples samples(extent);

	const auto values = samples.get_samples();
	const auto ends = samples.get_shell_ends();
	REQUIRE( ends.size() == extent / 2 + 1 );
	for (std::size_t i = 1; i < values.size(); ++i)
	{
		const auto &before = values[i - 1];
		const auto &after = values[i];
		const auto ordered =
			before.shell < after.shell ||
			(before.shell == after.shell && before.k_y < after.k_y) ||
			(
				before.shell == after.shell &&
				before.k_y == after.k_y &&
				before.k_x < after.k_x
			);
		CHECK( ordered );
	}
	for (std::size_t shell = 0; shell < ends.size(); ++shell)
	{
		const auto end = static_cast<std::size_t>(ends[shell]);
		REQUIRE( end <= values.size() );
		REQUIRE( end > 0 );
		CHECK( values[end - 1].shell <= shell );
		if (end < values.size())
		{
			CHECK( values[end].shell > shell );
		}
	}
	CHECK( static_cast<std::size_t>(ends[ends.size() - 1]) == values.size() );
}

TEST_CASE(
	"slice_samples should leave out the Nyquist column and row of an even "
	"extent",
	"[slice_samples]"
)
{
	const cuda::slice_samples samples(4);

	// k_x in {0, 1} and k_y in {-1, 0, 1}: (1, 1) is of shell 1.
	REQUIRE( samples.get_samples().size() == 6 );
	REQUIRE( samples.get_shell_ends().size() == 3 );
	CHECK( samples.get_shell_ends()[0] == 1 );
	CHECK( samples.get_shell_ends()[1] == 6 );
	CHECK( samples.get_shell_ends()[2] == 6 );
	CHECK( samples.get_samples()[0].k_x == 0 );
	CHECK( samples.get_samples()[0].k_y == 0 );
	CHECK( samples.get_samples()[1].k_x == 0 );
	CHECK( samples.get_samples()[1].k_y == -1 );
}

TEST_CASE(
	"slice_samples should count the samples of the extents a matching was "
	"measured with",
	"[slice_samples]"
)
{
	CHECK( cuda::count_slice_samples(128) == 6572 );
	CHECK( cuda::count_slice_samples(129) == 6607 );
	CHECK( cuda::count_slice_samples(256) == 26026 );
}

TEST_CASE(
	"slice_samples should refuse an extent whose frequencies do not fit a "
	"sample",
	"[slice_samples]"
)
{
	CHECK_THROWS_AS(
		cuda::slice_samples(cuda::slice_samples::max_extent + 1),
		std::invalid_argument
	);
}

TEST_CASE(
	"a slice_samples_key should name the device, the extent and the table",
	"[slice_samples]"
)
{
	using table = cuda::slice_samples_key::table;
	const cuda::slice_samples_key key(0, 64, table::samples);
	const cuda::slice_samples_key same(0, 64, table::samples);

	CHECK( key.equals(same) );
	CHECK( key.hash() == same.hash() );
	CHECK( !key.equals(cuda::slice_samples_key(1, 64, table::samples)) );
	CHECK( !key.equals(cuda::slice_samples_key(0, 65, table::samples)) );
	CHECK( !key.equals(cuda::slice_samples_key(0, 64, table::shell_ends)) );
}
