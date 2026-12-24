// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <dispatch/pivot_type_index.hpp>

#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/numerical/fixed_width_float.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/operation/type_rule/type_rule_alternatives.hpp>
#include <rexlib/ops/rules/type_rules.hpp>

#include <complex>
#include <cstddef>
#include <cstdint>

using namespace rexlib;

namespace
{

constexpr auto type_count = static_cast<std::size_t>(numerical_type::count);

constexpr std::size_t position_of(numerical_type type) noexcept
{
	return static_cast<std::size_t>(type);
}

} // anonymous namespace

TEST_CASE(
	"pivot_type_index should be the type of the operand that supplies the "
	"pivot",
	"[pivot_type_index]"
)
{
	STATIC_CHECK(
		cuda::pivot_type_index<
			ops::unary_real_of_rule<>,
			type_list<float32_t>,
			type_list<std::complex<float32_t>>
		>::value == position_of(numerical_type::complex_float32)
	);
	STATIC_CHECK(
		cuda::pivot_type_index<
			ops::nullary_free_rule<>,
			type_list<std::int16_t>,
			type_list<>
		>::value == position_of(numerical_type::int16)
	);
}

TEST_CASE(
	"pivot_type_index should lie among the entries of the alternative the "
	"operands follow",
	"[pivot_type_index]"
)
{
	using rule = type_rule_alternatives<
		ops::binary_homogeneous_rule<>,
		ops::binary_complex_by_real_rule,
		ops::binary_real_by_complex_rule
	>;
	using complex_type = std::complex<float64_t>;

	STATIC_CHECK(
		cuda::pivot_type_index<
			rule,
			type_list<complex_type>,
			type_list<complex_type, complex_type>
		>::value == position_of(numerical_type::complex_float64)
	);
	STATIC_CHECK(
		cuda::pivot_type_index<
			rule,
			type_list<complex_type>,
			type_list<complex_type, float64_t>
		>::value ==
			type_count + position_of(numerical_type::complex_float64)
	);
	STATIC_CHECK(
		cuda::pivot_type_index<
			rule,
			type_list<complex_type>,
			type_list<float64_t, complex_type>
		>::value == 2 * type_count + position_of(numerical_type::float64)
	);
}
