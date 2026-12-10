// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "../differential/tolerance.hpp"
#include "../differential/value_domain.hpp"
#include "elementwise_input_kind.hpp"
#include "elementwise_subject.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/operation/operand_specification.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/ops/arithmetic/add_operation.hpp>
#include <rexlib/ops/random/fold_in_key_operation.hpp>
#include <rexlib/ops/selection/where_operation.hpp>

#include <cstddef>
#include <memory>
#include <stdexcept>
#include <vector>

using namespace rexlib;
using rexlib::cuda::elementwise_subject;
using rexlib::cuda::value_domain;

namespace
{

elementwise_subject make_add_subject()
{
	return elementwise_subject(
		std::make_shared<ops::add_operation>(),
		16,
		elementwise_subject::anywhere(2),
		elementwise_subject::exactly(1)
	);
}

elementwise_subject make_where_subject()
{
	return elementwise_subject(
		std::make_shared<ops::where_operation>(),
		16,
		[] (numerical_type type)
		{
			return std::vector<numerical_type>{
				numerical_type::boolean,
				type,
				type,
			};
		},
		elementwise_subject::anywhere(3),
		elementwise_subject::exactly(1)
	);
}

} // anonymous namespace

TEST_CASE(
	"elementwise_subject should describe its operation",
	"[elementwise_subject][cpu]"
)
{
	const auto subject = make_add_subject();

	CHECK( subject.get_name() == "add" );
	CHECK( subject.get_input_count() == 2 );
	CHECK( subject.get_admitted_type_count() == 16 );
	CHECK( subject.get_operation() != nullptr );
}

TEST_CASE(
	"elementwise_subject should list the types the type rule admits",
	"[elementwise_subject][cpu]"
)
{
	const auto everything = make_add_subject();
	const elementwise_subject keys(
		std::make_shared<ops::fold_in_key_operation>(),
		1,
		elementwise_subject::anywhere(2),
		elementwise_subject::exactly(1)
	);

	CHECK(
		everything.list_admitted_types().size() ==
		static_cast<std::size_t>(numerical_type::count)
	);
	CHECK( everything.admits(numerical_type::complex_float16) );
	CHECK(
		keys.list_admitted_types() ==
		std::vector<numerical_type>{ numerical_type::uint64 }
	);
	CHECK_FALSE( keys.admits(numerical_type::int64) );
}

TEST_CASE(
	"elementwise_subject should sample one type of each size of element, or "
	"every admitted type when it admits none of those",
	"[elementwise_subject][cpu]"
)
{
	const auto everything = make_add_subject();
	const elementwise_subject keys(
		std::make_shared<ops::fold_in_key_operation>(),
		1,
		elementwise_subject::anywhere(2),
		elementwise_subject::exactly(1)
	);

	CHECK(
		everything.list_sampled_types() ==
		std::vector<numerical_type>{
			numerical_type::uint8,
			numerical_type::float16,
			numerical_type::int32,
			numerical_type::float64,
			numerical_type::complex_float64,
		}
	);
	CHECK(
		keys.list_sampled_types() ==
		std::vector<numerical_type>{ numerical_type::uint64 }
	);
}

TEST_CASE(
	"elementwise_subject should give every input the type of the pivot "
	"unless told otherwise",
	"[elementwise_subject][cpu]"
)
{
	const std::vector<numerical_type> types = {
		numerical_type::int16,
		numerical_type::complex_float32,
	};

	const auto same = make_add_subject().list_input_kinds(make_span(types));
	const auto mixed = make_where_subject().list_input_kinds(make_span(types));

	REQUIRE( same.size() == 2 );
	CHECK( same[0].type == numerical_type::int16 );
	CHECK(
		same[0].input_types ==
		std::vector<numerical_type>(2, numerical_type::int16)
	);
	CHECK( same[0].domains.size() == 2 );
	REQUIRE( mixed.size() == 2 );
	CHECK( mixed[1].type == numerical_type::complex_float32 );
	CHECK(
		mixed[1].input_types ==
		std::vector<numerical_type>{
			numerical_type::boolean,
			numerical_type::complex_float32,
			numerical_type::complex_float32,
		}
	);
	CHECK( make_where_subject().list_admitted_types().size() == 16 );
}

TEST_CASE(
	"elementwise_subject should list a kind per set of domains and leave "
	"out the types the type rule does not admit",
	"[elementwise_subject][cpu]"
)
{
	const elementwise_subject subject(
		std::make_shared<ops::fold_in_key_operation>(),
		1,
		[] (numerical_type)
		{
			return std::vector<elementwise_subject::domain_set>{
				{ value_domain(0.0, 1.0), value_domain(0.0, 1.0) },
				{ value_domain(2.0, 3.0), value_domain(4.0, 5.0) },
			};
		},
		elementwise_subject::exactly(1)
	);
	const std::vector<numerical_type> types = {
		numerical_type::float32,
		numerical_type::uint64,
	};

	const auto kinds = subject.list_input_kinds(make_span(types));

	REQUIRE( kinds.size() == 2 );
	CHECK( kinds[0].type == numerical_type::uint64 );
	CHECK( kinds[0].domains[1].get_high() == 1.0 );
	CHECK( kinds[1].type == numerical_type::uint64 );
	CHECK( kinds[1].domains[1].get_low() == 4.0 );
}

TEST_CASE(
	"elementwise_subject should make the case of inputs of given extents",
	"[elementwise_subject][cpu]"
)
{
	const auto subject = make_where_subject();
	const std::vector<numerical_type> types = { numerical_type::float32 };
	const auto kind = subject.list_input_kinds(make_span(types))[0];

	const auto broadcast = subject.make_case(kind, { { 5 }, { 3, 5 }, {} });
	const auto uniform =
		subject.make_case(kind, elementwise_subject::shape_type{ 4, 2 });

	REQUIRE( broadcast.get_inputs().size() == 3 );
	CHECK(
		broadcast.get_inputs()[0] ==
		operand_specification({ 5 }, numerical_type::boolean)
	);
	CHECK(
		broadcast.get_inputs()[2] ==
		operand_specification({}, numerical_type::float32)
	);
	REQUIRE( broadcast.get_outputs().size() == 1 );
	CHECK(
		broadcast.get_outputs()[0] ==
		operand_specification({ 3, 5 }, numerical_type::float32)
	);
	CHECK( broadcast.get_tolerances()[0].is_exact() );
	CHECK(
		uniform.get_inputs()[0] ==
		operand_specification({ 4, 2 }, numerical_type::boolean)
	);
	CHECK(
		uniform.get_outputs()[0] ==
		operand_specification({ 4, 2 }, numerical_type::float32)
	);
}

TEST_CASE(
	"elementwise_subject should set apart the notable values of the types "
	"it is told and of no others",
	"[elementwise_subject][cpu]"
)
{
	const auto subject = make_add_subject();
	const auto excepting = subject.except_notable_values_of({
		numerical_type::complex_float32,
		numerical_type::complex_float64,
	});

	CHECK_FALSE( subject.excepts_notable_values_of(numerical_type::float32) );
	CHECK_FALSE(
		subject.excepts_notable_values_of(numerical_type::complex_float32)
	);
	CHECK(
		excepting.excepts_notable_values_of(numerical_type::complex_float32)
	);
	CHECK(
		excepting.excepts_notable_values_of(numerical_type::complex_float64)
	);
	CHECK_FALSE(
		excepting.excepts_notable_values_of(numerical_type::complex_float16)
	);
	CHECK( excepting.get_name() == subject.get_name() );
	CHECK(
		excepting.list_admitted_types() == subject.list_admitted_types()
	);
}

TEST_CASE(
	"elementwise_subject should not set apart the notable values of a type "
	"the type rule does not admit",
	"[elementwise_subject][cpu]"
)
{
	const elementwise_subject keys(
		std::make_shared<ops::fold_in_key_operation>(),
		1,
		elementwise_subject::anywhere(2),
		elementwise_subject::exactly(1)
	);

	CHECK_THROWS_AS(
		keys.except_notable_values_of({ numerical_type::int64 }),
		std::invalid_argument
	);
}

TEST_CASE(
	"elementwise_subject should reject what it cannot make cases from",
	"[elementwise_subject][cpu]"
)
{
	const auto subject = make_add_subject();
	const std::vector<numerical_type> types = { numerical_type::float32 };
	const auto kind = subject.list_input_kinds(make_span(types))[0];

	CHECK_THROWS_AS(
		elementwise_subject(
			nullptr,
			16,
			elementwise_subject::anywhere(2),
			elementwise_subject::exactly(1)
		),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		elementwise_subject(
			std::make_shared<ops::add_operation>(),
			16,
			elementwise_subject::domain_sets_maker(),
			elementwise_subject::exactly(1)
		),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		elementwise_subject(
			std::make_shared<ops::add_operation>(),
			16,
			elementwise_subject::anywhere(2),
			elementwise_subject::tolerances_maker()
		),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		subject.make_case(
			kind,
			std::vector<elementwise_subject::shape_type>{ { 5 } }
		),
		std::invalid_argument
	);
}
