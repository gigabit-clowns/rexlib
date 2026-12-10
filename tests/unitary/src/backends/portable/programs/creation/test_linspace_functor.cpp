// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/creation/linspace_functor.hpp>

#include "../../fixtures/stand_in_complex.hpp"

#include <complex>
#include <cstddef>
#include <type_traits>

using namespace rexlib::portable;
using rexlib::test::stand_in_complex;

TEST_CASE(
	"linspace_functor should space the samples evenly up to the stop",
	"[linspace_functor]"
)
{
	const linspace_functor<double> sample(0.0, 1.0, 5, true);

	CHECK( sample(0) == 0.0 );
	CHECK( sample(1) == 0.25 );
	CHECK( sample(2) == 0.5 );
	CHECK( sample(3) == 0.75 );
	CHECK( sample(4) == 1.0 );
	CHECK( std::is_same<decltype(sample(0)), double>::value );
}

TEST_CASE(
	"linspace_functor should leave the stop out when it is not a sample",
	"[linspace_functor]"
)
{
	const linspace_functor<float> sample(0.0F, 1.0F, 4, false);

	CHECK( sample(0) == 0.0F );
	CHECK( sample(1) == 0.25F );
	CHECK( sample(2) == 0.5F );
	CHECK( sample(3) == 0.75F );
	CHECK( std::is_same<decltype(sample(0)), float>::value );
}

TEST_CASE(
	"linspace_functor should give the stop itself as the last sample",
	"[linspace_functor]"
)
{
	// The spacing rounds, so the arithmetic misses the stop: three times
	// the third of 0.9 is the double before 0.9.
	const linspace_functor<double> sample(0.0, 0.9, 4, true);

	CHECK( 0.0 + 3.0 * ((0.9 - 0.0) / 3.0) != 0.9 );
	CHECK( sample(0) == 0.0 );
	CHECK( sample(3) == 0.9 );
}

TEST_CASE(
	"linspace_functor should give the start as the single sample",
	"[linspace_functor]"
)
{
	CHECK( linspace_functor<double>(2.0, 5.0, 1, true)(0) == 2.0 );
	CHECK( linspace_functor<double>(2.0, 5.0, 1, false)(0) == 2.0 );
}

TEST_CASE(
	"linspace_functor should sample a segment of the complex plane",
	"[linspace_functor]"
)
{
	using complex = std::complex<double>;
	const linspace_functor<complex> sample(
		complex(0.0, 0.0),
		complex(2.0, 4.0),
		3,
		true
	);

	CHECK( sample(0) == complex(0.0, 0.0) );
	CHECK( sample(1) == complex(1.0, 2.0) );
	CHECK( sample(2) == complex(2.0, 4.0) );
	CHECK( std::is_same<decltype(sample(0)), complex>::value );
}

TEST_CASE(
	"linspace_functor should sample with a complex type that is not the "
	"standard library's",
	"[linspace_functor]"
)
{
	using complex = stand_in_complex<float>;
	const linspace_functor<complex> sample(
		complex(1.0F, -1.0F),
		complex(3.0F, 1.0F),
		4,
		false
	);

	CHECK( sample(0) == complex(1.0F, -1.0F) );
	CHECK( sample(1) == complex(1.5F, -0.5F) );
	CHECK( sample(3) == complex(2.5F, 0.5F) );
}
