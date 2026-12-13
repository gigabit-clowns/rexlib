// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/linalg/cross_functor.hpp>

#include <array>
#include <complex>
#include <cstdint>
#include <limits>

using namespace rexlib::portable;

TEST_CASE(
	"cross_functor should take the cross product of the basis vectors",
	"[cross_functor]"
)
{
	const cross_functor cross;
	const std::array<int, 3> x = {{ 1, 0, 0 }};
	const std::array<int, 3> y = {{ 0, 1, 0 }};
	const std::array<int, 3> z = {{ 0, 0, 1 }};

	CHECK( cross(x, y) == z );
	CHECK( cross(y, z) == x );
	CHECK( cross(z, x) == y );
	CHECK( cross(y, x) == (std::array<int, 3>{{ 0, 0, -1 }}) );
	CHECK( cross(x, x) == (std::array<int, 3>{{ 0, 0, 0 }}) );
}

TEST_CASE(
	"cross_functor should take the cross product of any two vectors",
	"[cross_functor]"
)
{
	const cross_functor cross;

	CHECK(
		cross(
			std::array<double, 3>{{ 1.0, 2.0, 3.0 }},
			std::array<double, 3>{{ 4.0, 5.0, 6.0 }}
		) == (std::array<double, 3>{{ -3.0, 6.0, -3.0 }})
	);
	CHECK(
		cross(
			std::array<float, 3>{{ 0.5F, -1.0F, 2.0F }},
			std::array<float, 3>{{ 3.0F, 0.25F, -4.0F }}
		) == (std::array<float, 3>{{ 3.5F, 8.0F, 3.125F }})
	);
}

TEST_CASE(
	"cross_functor should wrap the products and the differences to the "
	"type of the components",
	"[cross_functor]"
)
{
	const cross_functor cross;

	// 64·2 − 0 wraps to −128 in int8.
	CHECK(
		cross(
			std::array<std::int8_t, 3>{{ 0, 64, 0 }},
			std::array<std::int8_t, 3>{{ 0, 0, 2 }}
		) == (std::array<std::int8_t, 3>{{ -128, 0, 0 }})
	);

	// The largest int32 times 2 wraps to −2, whose negation is 2.
	using limits32 = std::numeric_limits<std::int32_t>;
	CHECK(
		cross(
			std::array<std::int32_t, 3>{{ limits32::max(), 0, 0 }},
			std::array<std::int32_t, 3>{{ 0, 0, 2 }}
		) == (std::array<std::int32_t, 3>{{ 0, 2, 0 }})
	);

	// 65535·65535 wraps to 1 in uint16, and 0 − 1 to 65535.
	CHECK(
		cross(
			std::array<std::uint16_t, 3>{{ 0, 0, 65535 }},
			std::array<std::uint16_t, 3>{{ 0, 65535, 0 }}
		) == (std::array<std::uint16_t, 3>{{ 65535, 0, 0 }})
	);
}

TEST_CASE(
	"cross_functor should multiply complex components without conjugating "
	"them",
	"[cross_functor]"
)
{
	using complex = std::complex<double>;
	const cross_functor cross;

	// (i, 0, 0) × (0, i, 0) = (0, 0, i·i) = (0, 0, −1).
	CHECK(
		cross(
			std::array<complex, 3>{{ complex(0, 1), 0.0, 0.0 }},
			std::array<complex, 3>{{ 0.0, complex(0, 1), 0.0 }}
		) == (std::array<complex, 3>{{ 0.0, 0.0, complex(-1, 0) }})
	);
}
