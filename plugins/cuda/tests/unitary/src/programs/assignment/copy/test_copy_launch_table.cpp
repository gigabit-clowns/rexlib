// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <programs/assignment/copy/copy_launch_table.hpp>
#include <programs/assignment/copy/copy_support.hpp>

#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/numerical/numerical_type_traits.hpp>

#include <cstddef>
#include <utility>

using namespace rexlib;

namespace
{

template <std::size_t To, std::size_t From>
bool is_supported() noexcept
{
	return cuda::copy_support<
		typename native_type_of<static_cast<numerical_type>(To)>::type,
		typename native_type_of<static_cast<numerical_type>(From)>::type
	>::value;
}

template <std::size_t To, std::size_t... From>
void check_row(std::index_sequence<From...> /*sources*/)
{
	(
		[]
		{
			INFO(
				to_string(static_cast<numerical_type>(To)) << " from " <<
				to_string(static_cast<numerical_type>(From))
			);
			CHECK(
				(cuda::copy_launchers[To][From] != nullptr) ==
				is_supported<To, From>()
			);
		}(),
		...
	);
}

template <std::size_t... To>
void check_table(std::index_sequence<To...> /*destinations*/)
{
	(check_row<To>(std::make_index_sequence<cuda::copy_type_count>()), ...);
}

} // anonymous namespace

TEST_CASE(
	"the copy launch table should have a launcher exactly for the pairs "
	"the CPU copies",
	"[copy_launch_table]"
)
{
	check_table(std::make_index_sequence<cuda::copy_type_count>());
}

TEST_CASE(
	"the copy launch table should copy every type into itself and no "
	"complex type into a real one",
	"[copy_launch_table]"
)
{
	const auto is_complex = [] (std::size_t type)
	{
		return get_category(static_cast<numerical_type>(type)) ==
			numerical_type_category::complex;
	};

	std::size_t supported = 0;
	for (std::size_t to = 0; to < cuda::copy_type_count; ++to)
	{
		CHECK( cuda::copy_launchers[to][to] != nullptr );
		for (std::size_t from = 0; from < cuda::copy_type_count; ++from)
		{
			if (is_complex(from) && !is_complex(to))
			{
				CHECK( cuda::copy_launchers[to][from] == nullptr );
			}
			supported += cuda::copy_launchers[to][from] != nullptr;
		}
	}

	// What the CPU's predicate admits of the 256 pairs.
	CHECK( supported == 200 );
}
