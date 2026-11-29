// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/libraries/eigen/gemm/eigen_gemm.hpp>

#include <rexlib/core/numerical/fixed_width_float.hpp>

#include <complex>
#include <cstdint>
#include <type_traits>

using namespace rexlib;
using namespace rexlib::cpu;

TEST_CASE(
	"eigen_gemm should support every arithmetic element type but half "
	"precision",
	"[eigen_gemm]"
)
{
	STATIC_REQUIRE( eigen_gemm::supports<float32_t>::value );
	STATIC_REQUIRE( eigen_gemm::supports<float64_t>::value );
	STATIC_REQUIRE( eigen_gemm::supports<std::complex<float32_t>>::value );
	STATIC_REQUIRE( eigen_gemm::supports<std::int8_t>::value );
	STATIC_REQUIRE( eigen_gemm::supports<std::uint64_t>::value );

	STATIC_REQUIRE( !eigen_gemm::supports<float16_t>::value );
	STATIC_REQUIRE( !eigen_gemm::supports<std::complex<float16_t>>::value );
}

TEST_CASE(
	"eigen_gemm should name the product it prepares for an element type",
	"[eigen_gemm]"
)
{
	STATIC_REQUIRE(
		std::is_same<
			eigen_gemm::product_type<float32_t>,
			eigen_gemm_product<float32_t>
		>::value
	);
}
