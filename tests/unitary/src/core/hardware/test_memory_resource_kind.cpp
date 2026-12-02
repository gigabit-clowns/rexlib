// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <rexlib/core/hardware/memory_resource_kind.hpp>

#include <tuple>

using namespace rexlib;

namespace
{

// Every memory_resource_kind, with its host and device affinity scores.
Catch::Generators::GeneratorWrapper<std::tuple<memory_resource_kind, int, int>>
scored_kinds()
{
	return Catch::Generators::table<memory_resource_kind, int, int>({
		{ memory_resource_kind::unified, 2, 3 },
		{ memory_resource_kind::managed, 1, 2 },
		{ memory_resource_kind::device_local, 0, 4 },
		{ memory_resource_kind::device_mapped, 2, 1 },
		{ memory_resource_kind::host_staging, 2, 0 },
		{ memory_resource_kind::host, 2, 0 }
	});
}

} // anonymous namespace

TEST_CASE(
	"score_host_affinity should return the expected score for each kind",
	"[memory_resource_kind]"
)
{
	memory_resource_kind kind;
	int host_score;
	std::tie(kind, host_score, std::ignore) = GENERATE(scored_kinds());

	CHECK( score_host_affinity(kind) == host_score );
}

TEST_CASE(
	"score_device_affinity should return the expected score for each kind",
	"[memory_resource_kind]"
)
{
	memory_resource_kind kind;
	int device_score;
	std::tie(kind, std::ignore, device_score) = GENERATE(scored_kinds());

	CHECK( score_device_affinity(kind) == device_score );
}

TEST_CASE(
	"is_host_accessible should return true iff score_host_affinity > 0",
	"[memory_resource_kind]"
)
{
	memory_resource_kind kind;
	int host_score;
	std::tie(kind, host_score, std::ignore) = GENERATE(scored_kinds());

	CHECK( is_host_accessible(kind) == (host_score > 0) );
}

TEST_CASE(
	"is_device_accessible should return true iff score_device_affinity > 0",
	"[memory_resource_kind]"
)
{
	memory_resource_kind kind;
	int device_score;
	std::tie(kind, std::ignore, device_score) = GENERATE(scored_kinds());

	CHECK( is_device_accessible(kind) == (device_score > 0) );
}
