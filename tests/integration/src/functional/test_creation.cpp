// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/functional/creation.hpp>

#include "../fixtures/deferred_fixture.hpp"

#include <catch2/catch_test_macros.hpp>

#include <rexlib/core/ndarray/array_ref.hpp>
#include <rexlib/core/ndarray/host_access.hpp>

#include <cstddef>

using namespace rexlib;

TEST_CASE_METHOD(
	deferred_fixture,
	"empty should give an array that waits for the commands that still use "
	"its memory",
	"[array_creation][deferred]"
)
{
	const auto user = submit([] {});
	const auto busy =
		make_busy_context(memory_resource_affinity::host, user);
	const std::size_t count = 3;
	auto x = empty(
		array_descriptor(
			strided_layout::make_contiguous_layout(make_span(&count, 1)),
			numerical_type::float32
		),
		memory_resource_affinity::host,
		busy
	);
	REQUIRE_FALSE( user.is_complete() );

	get_host_data(array_ref(x));

	CHECK( user.is_complete() );
}
