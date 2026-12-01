// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/core/dispatch/rule_program_builder.hpp>

#include "mock/mock_program_builder.hpp"

#include "../hardware/mock/mock_command_queue.hpp"
#include "../hardware/mock/mock_program.hpp"

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/dispatch/program_cache.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/numerical/fixed_width_float.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/numerical/numerical_type_traits.hpp>
#include <rexlib/core/operation/operation_declaration_macros.hpp>
#include <rexlib/core/operation/type_rule/operand_type_rule.hpp>
#include <rexlib/core/span.hpp>

#include <rexlib/ops/ops_component.hpp>
#include <rexlib/ops/rules/shape_rules.hpp>
#include <rexlib/ops/rules/type_rules.hpp>

#include <trompeloeil.hpp>

#include <cstddef>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

using namespace rexlib;
using trompeloeil::_;

namespace
{

// A unary operation over the real types, without core axes.
REXLIB_DECLARE_OPERATION(
	probe,
	ops::ops_component,
	REXLIB_OPERANDS("result"),
	REXLIB_OPERANDS("value"),
	ops::unary_elementwise_shape_rule,
	ops::unary_homogeneous_rule<>
);

// An operation whose operands each have a core of two axes.
REXLIB_DECLARE_OPERATION(
	matrix_probe,
	ops::ops_component,
	REXLIB_OPERANDS("result"),
	REXLIB_OPERANDS("left", "right"),
	ops::matrix_multiply_shape_rule,
	ops::binary_homogeneous_rule<>
);

// An operation whose output type is one of its parameters.
class target_type
{
public:
	explicit target_type(numerical_type type) noexcept
		: m_type(type)
	{
	}

	numerical_type get_type() const noexcept
	{
		return m_type;
	}

private:
	numerical_type m_type;
};

struct type_of
{
	template <typename Parameters>
	static numerical_type get(const Parameters &parameters) noexcept
	{
		return parameters.get_type();
	}
};

REXLIB_DECLARE_PARAMETRIC_OPERATION(
	astype_probe,
	ops::ops_component,
	REXLIB_OPERANDS("result"),
	REXLIB_OPERANDS("value"),
	ops::unary_elementwise_shape_rule,
	target_type,
	operand_type_rule<
		type_list<pivot_from_operation<type_of>, pivot_from_input<0>>,
		type_list<slot_same_as<0>>,
		type_list<slot_same_as<1>>
	>
);

// A backend that cannot execute half precision.
template <typename... Types>
struct reject_float16;

template <typename T>
struct reject_float16<T>
	: std::integral_constant<bool, !std::is_same<T, float16_t>::value>
{
};

// A builder whose base and whose hooks are mocks. The plan is the rank of
// the first output, and the element types reach the mock as data types.
template <
	typename Op,
	template <typename...> class Support = rule_always_supported
>
class probe_program_builder final
	: public rule_program_builder<
		probe_program_builder<Op, Support>,
		mock_program_builder,
		Op,
		Support
	>
{
public:
	MAKE_CONST_MOCK1(plan_of, std::size_t(std::size_t output_rank));
	MAKE_CONST_MOCK5(
		program_of,
		std::shared_ptr<program>(
			std::size_t plan,
			std::vector<numerical_type> output_types,
			std::vector<numerical_type> input_types,
			command_queue *queue,
			program_cache *cache
		)
	);

	std::size_t make_plan(
		const Op&,
		span<const operand_descriptor> output_descriptors,
		span<const operand_descriptor>
	) const
	{
		return plan_of(output_descriptors[0].get_layout().get_rank());
	}

	template <typename... Outs, typename... Ins>
	std::shared_ptr<program> make_program(
		const Op&,
		std::size_t &plan,
		type_list<Outs...>,
		type_list<Ins...>,
		command_queue &queue,
		program_cache *cache
	) const
	{
		return program_of(
			plan,
			std::vector<numerical_type>{ numerical_type_of<Outs>::value... },
			std::vector<numerical_type>{ numerical_type_of<Ins>::value... },
			&queue,
			cache
		);
	}
};

operand_descriptor make_operand_descriptor(
	const std::vector<std::size_t> &extents,
	numerical_type type = numerical_type::float32
)
{
	return operand_descriptor(
		strided_layout::make_contiguous_layout(make_span(extents)),
		type,
		nullptr
	);
}

} // anonymous namespace

TEST_CASE(
	"rule_program_builder should report the operation it targets",
	"[rule_program_builder]"
)
{
	const probe_program_builder<probe_operation> builder;

	CHECK( builder.get_operation_id() == operation_id::of<probe_operation>() );
}

TEST_CASE(
	"rule_program_builder should be as suitable as its base for operands "
	"its rules admit",
	"[rule_program_builder]"
)
{
	const probe_program_builder<probe_operation> builder;
	const mock_program_builder &base = builder;
	const probe_operation operation;
	mock_command_queue queue;
	const std::vector<operand_descriptor> outputs {
		make_operand_descriptor({ 4 })
	};
	const std::vector<operand_descriptor> inputs {
		make_operand_descriptor({ 4 })
	};
	REQUIRE_CALL(base, get_suitability(_, _, _, _))
		.LR_WITH(&_4 == &queue)
		.RETURN(backend_priority::optimal);

	const auto suitability = builder.get_suitability(
		operation, make_span(outputs), make_span(inputs), queue
	);

	CHECK( suitability == backend_priority::optimal );
}

TEST_CASE(
	"rule_program_builder should decline what its base declines",
	"[rule_program_builder]"
)
{
	const probe_program_builder<probe_operation> builder;
	const mock_program_builder &base = builder;
	const probe_operation operation;
	mock_command_queue queue;
	const std::vector<operand_descriptor> outputs {
		make_operand_descriptor({ 4 })
	};
	const std::vector<operand_descriptor> inputs {
		make_operand_descriptor({ 4 })
	};
	REQUIRE_CALL(base, get_suitability(_, _, _, _))
		.RETURN(backend_priority::unsupported);

	const auto suitability = builder.get_suitability(
		operation, make_span(outputs), make_span(inputs), queue
	);

	CHECK( suitability == backend_priority::unsupported );
}

TEST_CASE(
	"rule_program_builder should decline an operand count the operation "
	"does not have",
	"[rule_program_builder]"
)
{
	const probe_program_builder<probe_operation> builder;
	const mock_program_builder &base = builder;
	const probe_operation operation;
	mock_command_queue queue;
	const std::vector<operand_descriptor> outputs {
		make_operand_descriptor({ 4 })
	};
	const std::vector<operand_descriptor> inputs {
		make_operand_descriptor({ 4 }),
		make_operand_descriptor({ 4 })
	};
	ALLOW_CALL(base, get_suitability(_, _, _, _))
		.RETURN(backend_priority::normal);

	const auto suitability = builder.get_suitability(
		operation, make_span(outputs), make_span(inputs), queue
	);

	CHECK( suitability == backend_priority::unsupported );
}

TEST_CASE(
	"rule_program_builder should decline an operand with fewer axes than "
	"its core",
	"[rule_program_builder]"
)
{
	const probe_program_builder<matrix_probe_operation> builder;
	const mock_program_builder &base = builder;
	const matrix_probe_operation operation;
	mock_command_queue queue;
	const std::vector<operand_descriptor> outputs {
		make_operand_descriptor({ 3, 3 })
	};
	ALLOW_CALL(base, get_suitability(_, _, _, _))
		.RETURN(backend_priority::normal);

	SECTION( "every operand has the two axes of its core" )
	{
		const std::vector<operand_descriptor> inputs {
			make_operand_descriptor({ 3, 3 }),
			make_operand_descriptor({ 5, 3, 3 })
		};

		const auto suitability = builder.get_suitability(
			operation, make_span(outputs), make_span(inputs), queue
		);

		CHECK( suitability == backend_priority::normal );
	}

	SECTION( "an input has one axis" )
	{
		const std::vector<operand_descriptor> inputs {
			make_operand_descriptor({ 3, 3 }),
			make_operand_descriptor({ 3 })
		};

		const auto suitability = builder.get_suitability(
			operation, make_span(outputs), make_span(inputs), queue
		);

		CHECK( suitability == backend_priority::unsupported );
	}
}

TEST_CASE(
	"rule_program_builder should decline element types its support "
	"predicate rejects",
	"[rule_program_builder]"
)
{
	const probe_program_builder<probe_operation, reject_float16> builder;
	const mock_program_builder &base = builder;
	const probe_operation operation;
	mock_command_queue queue;
	ALLOW_CALL(base, get_suitability(_, _, _, _))
		.RETURN(backend_priority::normal);

	const auto suitability_of = [&] (numerical_type type)
	{
		const std::vector<operand_descriptor> outputs {
			make_operand_descriptor({ 4 }, type)
		};
		const std::vector<operand_descriptor> inputs {
			make_operand_descriptor({ 4 }, type)
		};
		return builder.get_suitability(
			operation, make_span(outputs), make_span(inputs), queue
		);
	};

	CHECK( suitability_of(numerical_type::float32) == backend_priority::normal );
	CHECK(
		suitability_of(numerical_type::float16) ==
		backend_priority::unsupported
	);
}

TEST_CASE(
	"rule_program_builder should decline data types the type rule does not "
	"resolve with those of the operation",
	"[rule_program_builder]"
)
{
	const probe_program_builder<astype_probe_operation> builder;
	const mock_program_builder &base = builder;
	mock_command_queue queue;
	const std::vector<operand_descriptor> outputs {
		make_operand_descriptor({ 4 }, numerical_type::float64)
	};
	const std::vector<operand_descriptor> inputs {
		make_operand_descriptor({ 4 }, numerical_type::int32)
	};
	ALLOW_CALL(base, get_suitability(_, _, _, _))
		.RETURN(backend_priority::normal);

	const astype_probe_operation matching(numerical_type::float64);
	CHECK(
		builder.get_suitability(
			matching, make_span(outputs), make_span(inputs), queue
		) == backend_priority::normal
	);

	const astype_probe_operation other(numerical_type::float32);
	CHECK(
		builder.get_suitability(
			other, make_span(outputs), make_span(inputs), queue
		) == backend_priority::unsupported
	);
}

TEST_CASE(
	"rule_program_builder should build the program its derived builder "
	"makes from its plan and the resolved element types",
	"[rule_program_builder]"
)
{
	const probe_program_builder<astype_probe_operation> builder;
	const astype_probe_operation operation(numerical_type::float64);
	mock_command_queue queue;
	program_cache cache(4);
	const std::vector<operand_descriptor> outputs {
		make_operand_descriptor({ 2, 4 }, numerical_type::float64)
	};
	const std::vector<operand_descriptor> inputs {
		make_operand_descriptor({ 2, 4 }, numerical_type::int32)
	};
	const std::shared_ptr<program> made = std::make_shared<mock_program>();
	REQUIRE_CALL(builder, plan_of(2U))
		.RETURN(7U);
	REQUIRE_CALL(
		builder,
		program_of(
			7U,
			std::vector<numerical_type>{ numerical_type::float64 },
			std::vector<numerical_type>{ numerical_type::int32 },
			&queue,
			&cache
		)
	)
		.RETURN(made);

	const auto built = builder.build(
		operation, make_span(outputs), make_span(inputs), queue, &cache
	);

	CHECK( built == made );
}

TEST_CASE(
	"rule_program_builder should name the operation when it rejects an "
	"operand count",
	"[rule_program_builder]"
)
{
	const probe_program_builder<probe_operation> builder;
	const probe_operation operation;
	mock_command_queue queue;
	const std::vector<operand_descriptor> one {
		make_operand_descriptor({ 4 })
	};
	const std::vector<operand_descriptor> two {
		make_operand_descriptor({ 4 }),
		make_operand_descriptor({ 4 })
	};

	const auto message_of = [&] (
		const std::vector<operand_descriptor> &outputs,
		const std::vector<operand_descriptor> &inputs
	)
	{
		try
		{
			builder.build(
				operation,
				make_span(outputs),
				make_span(inputs),
				queue,
				nullptr
			);
		}
		catch (const std::invalid_argument &error)
		{
			return std::string(error.what());
		}
		return std::string();
	};

	const auto output_message = message_of(two, one);
	CHECK( output_message.find("probe") != std::string::npos );
	CHECK( output_message.find("output") != std::string::npos );

	const auto input_message = message_of(one, two);
	CHECK( input_message.find("probe") != std::string::npos );
	CHECK( input_message.find("input") != std::string::npos );
}
