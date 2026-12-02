// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_exception.hpp>

#include <rexlib/core/numerical/numerical_type_dispatch.hpp>

#include <complex>
#include <cstdint>
#include <stdexcept>
#include <tuple>
#include <typeindex>
#include <utility>

using namespace rexlib;

namespace
{

// Every valid numerical_type, with the C++ type it is dispatched to.
Catch::Generators::GeneratorWrapper<std::tuple<numerical_type, std::type_index>>
dispatched_types()
{
	return Catch::Generators::table<numerical_type, std::type_index>({
		{ numerical_type::char8, typeid(char) },
		{ numerical_type::boolean, typeid(bool) },
		{ numerical_type::int8, typeid(std::int8_t) },
		{ numerical_type::uint8, typeid(std::uint8_t) },
		{ numerical_type::int16, typeid(std::int16_t) },
		{ numerical_type::uint16, typeid(std::uint16_t) },
		{ numerical_type::int32, typeid(std::int32_t) },
		{ numerical_type::uint32, typeid(std::uint32_t) },
		{ numerical_type::int64, typeid(std::int64_t) },
		{ numerical_type::uint64, typeid(std::uint64_t) },
		{ numerical_type::float16, typeid(float16_t) },
		{ numerical_type::float32, typeid(float32_t) },
		{ numerical_type::float64, typeid(float64_t) },
		{
			numerical_type::complex_float16,
			typeid(std::complex<float16_t>)
		},
		{
			numerical_type::complex_float32,
			typeid(std::complex<float32_t>)
		},
		{
			numerical_type::complex_float64,
			typeid(std::complex<float64_t>)
		}
	});
}

} // anonymous namespace

TEST_CASE(
	"dispatch_numerical_types called with a single argument and default "
	"mapping should invoke an appropriately typed function",
	"[numerical_type_dispatch]"
)
{
	numerical_type type;
	std::type_index expected_type(typeid(void));
	std::tie(type, expected_type) = GENERATE(dispatched_types());

	const auto dispatched_type = dispatch_numerical_types(
		[] (auto tag)
		{
			using type = typename decltype(tag)::type;
			return std::type_index(typeid(type));
		},
		type
	);

	CHECK( dispatched_type == expected_type );
}

TEST_CASE(
	"dispatch_numerical_types called with two arguments and default mapping "
	"should invoke an appropriately typed function",
	"[numerical_type_dispatch]"
)
{
	numerical_type type0;
	std::type_index expected_type0(typeid(void));
	std::tie(type0, expected_type0) = GENERATE(dispatched_types());
	numerical_type type1;
	std::type_index expected_type1(typeid(void));
	std::tie(type1, expected_type1) = GENERATE(dispatched_types());

	const auto dispatched = dispatch_numerical_types(
		[] (auto tag0, auto tag1)
		{
			using type0 = typename decltype(tag0)::type;
			using type1 = typename decltype(tag1)::type;
			return std::make_pair(
				std::type_index(typeid(type0)),
				std::type_index(typeid(type1))
			);
		},
		type0,
		type1
	);

	CHECK( dispatched.first == expected_type0 );
	CHECK( dispatched.second == expected_type1 );
}

TEST_CASE(
	"dispatch_numerical_types called with an invalid type should throw",
	"[numerical_type_dispatch]"
)
{
	const auto type = GENERATE(
		numerical_type::unknown,
		numerical_type::count
	);

	CHECK_THROWS_MATCHES(
		dispatch_numerical_types([] (auto) {}, type),
		std::invalid_argument,
		Catch::Matchers::Message("Unknown numerical type")
	);
}

TEST_CASE(
	"dispatch_numerical_types called with an invalid type among valid ones "
	"should throw",
	"[numerical_type_dispatch]"
)
{
	const auto valid = std::get<0>(GENERATE(dispatched_types()));
	const auto invalid = GENERATE(
		numerical_type::unknown,
		numerical_type::count
	);

	CHECK_THROWS_AS(
		dispatch_numerical_types([] (auto, auto) {}, valid, invalid),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		dispatch_numerical_types([] (auto, auto) {}, invalid, valid),
		std::invalid_argument
	);
}
