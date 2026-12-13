// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <hardware/error.hpp>
#include <libraries/cufft/fft/cufft_error.hpp>

#include <cufft.h>

#include <new>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using namespace rexlib;

TEST_CASE(
	"checking a cuFFT result should only throw on failure",
	"[cufft_error]"
)
{
	CHECK_NOTHROW( REXLIB_CUFFT_CHECK(CUFFT_SUCCESS) );
	CHECK_THROWS_AS( REXLIB_CUFFT_CHECK(CUFFT_INVALID_PLAN), cuda::error );
}

TEST_CASE(
	"checking a cuFFT result should report running out of memory as such",
	"[cufft_error]"
)
{
	// A plan that runs out of memory as it is made fails, and nothing
	// retries it; the type says what happened.
	CHECK_THROWS_AS( REXLIB_CUFFT_CHECK(CUFFT_ALLOC_FAILED), std::bad_alloc );

	// Anything else is an ordinary error, which is not a bad_alloc.
	CHECK_THROWS_AS(
		REXLIB_CUFFT_CHECK(CUFFT_INVALID_VALUE),
		std::runtime_error
	);
}

TEST_CASE(
	"a cuFFT error should name the result, the call and where it was made",
	"[cufft_error]"
)
{
	// cuFFT describes none of its results, so each is named by the plugin.
	const std::vector<std::pair<cufftResult, std::string>> results = {
		{ CUFFT_INVALID_PLAN, "CUFFT_INVALID_PLAN" },
		{ CUFFT_INVALID_TYPE, "CUFFT_INVALID_TYPE" },
		{ CUFFT_INVALID_VALUE, "CUFFT_INVALID_VALUE" },
		{ CUFFT_INTERNAL_ERROR, "CUFFT_INTERNAL_ERROR" },
		{ CUFFT_EXEC_FAILED, "CUFFT_EXEC_FAILED" },
		{ CUFFT_SETUP_FAILED, "CUFFT_SETUP_FAILED" },
		{ CUFFT_INVALID_SIZE, "CUFFT_INVALID_SIZE" },
		{ CUFFT_UNALIGNED_DATA, "CUFFT_UNALIGNED_DATA" },
		{ CUFFT_INVALID_DEVICE, "CUFFT_INVALID_DEVICE" },
		{ CUFFT_NO_WORKSPACE, "CUFFT_NO_WORKSPACE" },
		{ CUFFT_NOT_IMPLEMENTED, "CUFFT_NOT_IMPLEMENTED" },
		{ CUFFT_NOT_SUPPORTED, "CUFFT_NOT_SUPPORTED" },
	};

	for (const auto &entry : results)
	{
		INFO( entry.second );
		const auto result = entry.first;
		try
		{
			REXLIB_CUFFT_CHECK(result);
			FAIL( "The check should have thrown." );
		}
		catch (const cuda::error &e)
		{
			const std::string message = e.what();
			CHECK( message.find(entry.second) != std::string::npos );
			CHECK( message.find("result") != std::string::npos );
			CHECK( message.find(__FILE__) != std::string::npos );
		}
	}
}

TEST_CASE(
	"a cuFFT error should give the number of a result it does not name",
	"[cufft_error]"
)
{
	// A result one toolkit defines and the other does not, or deprecates.
	const int unnamed = 0x13;

	try
	{
		REXLIB_CUFFT_CHECK(unnamed);
		FAIL( "The check should have thrown." );
	}
	catch (const cuda::error &e)
	{
		const std::string message = e.what();
		CHECK( message.find("(19)") != std::string::npos );
		CHECK( message.find("unnamed") != std::string::npos );
	}
}

TEST_CASE(
	"checking a cuFFT result without throwing should never throw",
	"[cufft_error]"
)
{
	// Meant for destructors, which have nowhere to report a failure to.
	CHECK_NOTHROW( REXLIB_CUFFT_CHECK_NO_THROW(CUFFT_SUCCESS) );
	CHECK_NOTHROW( REXLIB_CUFFT_CHECK_NO_THROW(CUFFT_INVALID_PLAN) );
	CHECK_NOTHROW( REXLIB_CUFFT_CHECK_NO_THROW(CUFFT_ALLOC_FAILED) );
}
