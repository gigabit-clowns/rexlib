// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <em/skeletons/central_slice/coarse_weight_probe.hpp>

#include "../../../hardware/test_driver.hpp"

#include <rexlib/core/dispatch/program_cache.hpp>

using namespace rexlib;

TEST_CASE(
	"probe_coarse_weights should find the weights of linear filtering "
	"coarse, and pass a device by its largest error",
	"[coarse_weight_probe]"
)
{
	if (!cuda::has_test_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const auto probe = cuda::probe_coarse_weights(0);

	// The hardware weighs with a fixed-point fraction, so some weight
	// differs from the exact one, by a few 2^-8 at most. Whether that is
	// within what coarse allows is the device's: an RTX A500 reaches 2.3
	// 2^-8, beyond 2^-7.
	CHECK( probe.largest_error > 0.0 );
	CHECK( probe.largest_error < 1.0 / 64.0 );
	CHECK( probe.passes == (probe.largest_error <= cuda::coarse_weight_limit) );
	// The same bits each time.
	CHECK( cuda::probe_coarse_weights(0).largest_error == probe.largest_error );
}

TEST_CASE(
	"find_coarse_weight_probe should probe a device once for a cache",
	"[coarse_weight_probe]"
)
{
	if (!cuda::has_test_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	program_cache cache(4);

	const auto first = cuda::find_coarse_weight_probe(&cache, 0);
	const auto again = cuda::find_coarse_weight_probe(&cache, 0);
	const auto uncached = cuda::find_coarse_weight_probe(nullptr, 0);

	CHECK( again == first );
	CHECK( uncached != first );
	CHECK( uncached->largest_error == first->largest_error );
	CHECK( uncached->passes == first->passes );
}

TEST_CASE(
	"coarse_weight_probe_key should name a device",
	"[coarse_weight_probe]"
)
{
	const cuda::coarse_weight_probe_key first(0);
	const cuda::coarse_weight_probe_key same(0);
	const cuda::coarse_weight_probe_key other(1);

	CHECK( first.equals(same) );
	CHECK( first.hash() == same.hash() );
	CHECK_FALSE( first.equals(other) );
}
