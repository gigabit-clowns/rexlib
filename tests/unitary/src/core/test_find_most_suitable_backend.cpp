// SPDX-License-Identifier: GPL-3.0-only

#include <core/find_most_suitable_backend.hpp>

#include <catch2/catch_test_macros.hpp>

#include <iterator>
#include <vector>

using namespace rexlib;

namespace
{

backend_priority identity(backend_priority priority)
{
	return priority;
}

} // anonymous namespace

TEST_CASE(
	"find_most_suitable_backend should return last for an empty range",
	"[find_most_suitable_backend]"
)
{
	const std::vector<backend_priority> priorities;

	const auto ite = find_most_suitable_backend(
		priorities.cbegin(),
		priorities.cend(),
		identity
	);

	CHECK( ite == priorities.cend() );
}

TEST_CASE(
	"find_most_suitable_backend should return last when every candidate is "
	"unsupported",
	"[find_most_suitable_backend]"
)
{
	const std::vector<backend_priority> priorities = {
		backend_priority::unsupported,
		backend_priority::unsupported
	};

	const auto ite = find_most_suitable_backend(
		priorities.cbegin(),
		priorities.cend(),
		identity
	);

	CHECK( ite == priorities.cend() );
}

TEST_CASE(
	"find_most_suitable_backend should return the candidate of the highest "
	"priority",
	"[find_most_suitable_backend]"
)
{
	const std::vector<backend_priority> priorities = {
		backend_priority::fallback,
		backend_priority::unsupported,
		backend_priority::optimal,
		backend_priority::normal
	};

	const auto ite = find_most_suitable_backend(
		priorities.cbegin(),
		priorities.cend(),
		identity
	);

	CHECK( std::distance(priorities.cbegin(), ite) == 2 );
}

TEST_CASE(
	"find_most_suitable_backend should return the first of the candidates "
	"that share the highest priority",
	"[find_most_suitable_backend]"
)
{
	const std::vector<backend_priority> priorities = {
		backend_priority::fallback,
		backend_priority::normal,
		backend_priority::normal
	};

	const auto ite = find_most_suitable_backend(
		priorities.cbegin(),
		priorities.cend(),
		identity
	);

	CHECK( std::distance(priorities.cbegin(), ite) == 1 );
}
