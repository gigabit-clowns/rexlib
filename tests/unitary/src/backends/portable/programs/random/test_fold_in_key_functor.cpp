// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/random/fold_in_key_functor.hpp>

#include <rexlib/backends/portable/random/random_key.hpp>

#include <cstdint>
#include <type_traits>

using namespace rexlib::portable;

TEST_CASE(
	"fold_in_key_functor should reproduce a known answer",
	"[fold_in_key_functor]"
)
{
	const fold_in_key_functor fold_in_key;

	CHECK( fold_in_key(0, 0) == 0x1348e23f2dce73e5u );
	CHECK( fold_in_key(0x0123456789abcdefu, 5) == 0x3fe5d80eb1043319u );
	CHECK(
		std::is_same<decltype(fold_in_key(0, 0)), std::uint64_t>::value
	);
}

TEST_CASE(
	"fold_in_key_functor should derive the key derive_key does",
	"[fold_in_key_functor]"
)
{
	const fold_in_key_functor fold_in_key;
	const std::uint64_t key = 0xfedcba9876543210u;

	for (std::uint64_t data = 0; data < 16; ++data)
	{
		CHECK( fold_in_key(key, data) == derive_key(key, data) );
		CHECK( fold_in_key(data, key) == derive_key(data, key) );
	}
	CHECK( fold_in_key(key, 1) != fold_in_key(key, 2) );
}
