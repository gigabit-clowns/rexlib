// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/hardware/busy_flag.hpp>

#include <mutex>

using namespace rexlib::cpu;

TEST_CASE(
	"busy_flag should be raised by the first attempt only",
	"[busy_flag]"
)
{
	busy_flag flag;

	CHECK( flag.try_lock() );
	CHECK_FALSE( flag.try_lock() );
	CHECK_FALSE( flag.try_lock() );
}

TEST_CASE(
	"busy_flag should be raised again once it is lowered",
	"[busy_flag]"
)
{
	busy_flag flag;
	REQUIRE( flag.try_lock() );

	flag.unlock();

	CHECK( flag.try_lock() );
}

TEST_CASE(
	"busy_flag should be lowered by the std::unique_lock that raised it",
	"[busy_flag]"
)
{
	busy_flag flag;

	{
		const std::unique_lock<busy_flag> lock(flag, std::try_to_lock);
		REQUIRE( lock.owns_lock() );

		const std::unique_lock<busy_flag> other(flag, std::try_to_lock);
		CHECK_FALSE( other.owns_lock() );
	}

	CHECK( flag.try_lock() );
}
