// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <rexlib/core/operation/type_rule/rule_type_dispatch.hpp>

#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/operation/operation_descriptor.hpp>
#include <rexlib/core/operation/type_rule/type_rule_alternatives.hpp>
#include <rexlib/core/platform/constexpr.hpp>
#include <rexlib/ops/rules/type_rules.hpp>

#include "mock/mock_factory.hpp"

#include <trompeloeil.hpp>

#include <array>
#include <memory>
#include <stdexcept>
#include <type_traits>
#include <vector>

using namespace rexlib;

namespace
{

// A backend that cannot execute half precision, which is a narrowing of
// what the operation itself allows rather than a restatement of it.
template <typename... Ts>
struct reject_float16;

template <typename T>
struct reject_float16<T>
	: std::integral_constant<bool, !std::is_same<T, float16_t>::value>
{
};

// The type dispatch names the operation when it rejects one, so the tests
// need something for it to name.
const operation_descriptor& probe_descriptor()
{
	static REXLIB_CONST_CONSTEXPR auto outputs =
		make_operand_names("result");
	static REXLIB_CONST_CONSTEXPR auto inputs =
		make_operand_names("left", "right");
	static const operation_descriptor instance = make_operation_descriptor(
		"rexlib.test",
		"probe",
		outputs,
		inputs
	);
	return instance;
}

using binary_rule = ops::binary_homogeneous_rule<>;
using abs_rule = ops::unary_real_of_rule<arithmetic_type_domain>;
using convert_rule = ops::converting_rule<>;
using scaling_rule = type_rule_alternatives<
	ops::binary_homogeneous_rule<>,
	ops::binary_complex_by_real_rule,
	ops::binary_real_by_complex_rule
>;

} // anonymous namespace

TEST_CASE(
	"rule_type_dispatch repeats the pivot across a homogeneous rule",
	"[rule_type_dispatch]"
)
{
	mock_factory factory;

	REQUIRE_CALL(
		factory,
		call(
			std::vector<numerical_type>{ numerical_type::float32 },
			std::vector<numerical_type>{
				numerical_type::float32,
				numerical_type::float32
			}
		)
	).RETURN(nullptr);

	rule_type_dispatch<binary_rule>::dispatch(
		probe_descriptor(),
		factory,
		std::array<numerical_type, 1>{ numerical_type::float32 },
		std::array<numerical_type, 2>{
			numerical_type::float32,
			numerical_type::float32
		}
	);
}

TEST_CASE(
	"rule_type_dispatch derives an operand type from its transform",
	"[rule_type_dispatch]"
)
{
	mock_factory factory;

	// This is what abs needed a hand written type dispatch for: the output is
	// the real counterpart of the input, and the rule already says so.
	REQUIRE_CALL(
		factory,
		call(
			std::vector<numerical_type>{ numerical_type::float64 },
			std::vector<numerical_type>{ numerical_type::complex_float64 }
		)
	).RETURN(nullptr);

	rule_type_dispatch<abs_rule>::dispatch(
		probe_descriptor(),
		factory,
		std::array<numerical_type, 1>{ numerical_type::float64 },
		std::array<numerical_type, 1>{ numerical_type::complex_float64 }
	);
}

TEST_CASE(
	"rule_type_dispatch resolves independent pivots for a converting rule",
	"[rule_type_dispatch]"
)
{
	mock_factory factory;

	REQUIRE_CALL(
		factory,
		call(
			std::vector<numerical_type>{ numerical_type::int16 },
			std::vector<numerical_type>{ numerical_type::float32 }
		)
	).RETURN(nullptr);

	rule_type_dispatch<convert_rule>::dispatch(
		probe_descriptor(),
		factory,
		std::array<numerical_type, 1>{ numerical_type::int16 },
		std::array<numerical_type, 1>{ numerical_type::float32 }
	);
}

TEST_CASE(
	"rule_type_dispatch rejects operands the rule does not admit",
	"[rule_type_dispatch]"
)
{
	using trompeloeil::_;

	mock_factory factory;
	FORBID_CALL(factory, call(_, _));

	CHECK_THROWS_AS(
		rule_type_dispatch<binary_rule>::dispatch(
			probe_descriptor(),
			factory,
			std::array<numerical_type, 1>{ numerical_type::float32 },
			std::array<numerical_type, 2>{
				numerical_type::float32,
				numerical_type::float64
			}
		),
		std::invalid_argument
	);
}

TEST_CASE(
	"rule_type_dispatch does not instantiate a rejected combination",
	"[rule_type_dispatch]"
)
{
	using trompeloeil::_;

	mock_factory factory;
	FORBID_CALL(factory, call(_, _));

	CHECK_THROWS_AS(
		(rule_type_dispatch<binary_rule, reject_float16>::dispatch(
			probe_descriptor(),
			factory,
			std::array<numerical_type, 1>{ numerical_type::float16 },
			std::array<numerical_type, 2>{
				numerical_type::float16,
				numerical_type::float16
			}
		)),
		std::invalid_argument
	);
}

TEST_CASE(
	"rule_type_dispatch reports support without throwing",
	"[rule_type_dispatch]"
)
{
	// Asking whether a configuration can be served is not an error, which
	// is what lets the program service fall through to another backend
	// instead of an unsupported type escaping from build().
	const std::array<numerical_type, 1> output = { numerical_type::float32 };
	const std::array<numerical_type, 2> matching = {
		numerical_type::float32,
		numerical_type::float32
	};
	const std::array<numerical_type, 2> mismatching = {
		numerical_type::float32,
		numerical_type::float64
	};

	CHECK( rule_type_dispatch<binary_rule>::is_supported(
		make_span(output.data(), output.size()),
		make_span(matching.data(), matching.size())
	) );

	CHECK( !rule_type_dispatch<binary_rule>::is_supported(
		make_span(output.data(), output.size()),
		make_span(mismatching.data(), mismatching.size())
	) );
}

TEST_CASE(
	"rule_type_dispatch reports a backend narrowing as unsupported",
	"[rule_type_dispatch]"
)
{
	const std::array<numerical_type, 1> output = { numerical_type::float16 };
	const std::array<numerical_type, 2> inputs = {
		numerical_type::float16,
		numerical_type::float16
	};

	// The operation admits float16; this backend does not. The rule is not
	// restated, only intersected.
	CHECK( rule_type_dispatch<binary_rule>::is_supported(
		make_span(output.data(), output.size()),
		make_span(inputs.data(), inputs.size())
	) );

	CHECK( !(rule_type_dispatch<binary_rule, reject_float16>::is_supported(
		make_span(output.data(), output.size()),
		make_span(inputs.data(), inputs.size())
	)) );
}

TEST_CASE(
	"rule_type_dispatch reports mismatching operand counts as unsupported",
	"[rule_type_dispatch]"
)
{
	const std::array<numerical_type, 1> output = { numerical_type::float32 };
	const std::array<numerical_type, 1> too_few = { numerical_type::float32 };

	CHECK( !rule_type_dispatch<binary_rule>::is_supported(
		make_span(output.data(), output.size()),
		make_span(too_few.data(), too_few.size())
	) );
}

TEST_CASE(
	"rule_type_dispatch reports an unknown data type as unsupported",
	"[rule_type_dispatch]"
)
{
	const std::array<numerical_type, 1> output = { numerical_type::unknown };
	const std::array<numerical_type, 2> inputs = {
		numerical_type::unknown,
		numerical_type::unknown
	};

	CHECK( !rule_type_dispatch<binary_rule>::is_supported(
		make_span(output.data(), output.size()),
		make_span(inputs.data(), inputs.size())
	) );
}

TEST_CASE(
	"rule_type_dispatch reifies the alternative the operands follow",
	"[rule_type_dispatch]"
)
{
	const auto real = numerical_type::float32;
	const auto complex = numerical_type::complex_float32;
	const auto inputs = GENERATE_COPY(
		std::array<numerical_type, 2>{ complex, complex },
		std::array<numerical_type, 2>{ complex, real },
		std::array<numerical_type, 2>{ real, complex }
	);
	const std::array<numerical_type, 1> outputs = { complex };

	mock_factory factory;
	REQUIRE_CALL(
		factory,
		call(
			std::vector<numerical_type>{ complex },
			std::vector<numerical_type>{ inputs[0], inputs[1] }
		)
	).RETURN(nullptr);

	CHECK( rule_type_dispatch<scaling_rule>::is_supported(
		make_span(outputs),
		make_span(inputs)
	) );
	rule_type_dispatch<scaling_rule>::dispatch(
		probe_descriptor(),
		factory,
		outputs,
		inputs
	);
}

TEST_CASE(
	"rule_type_dispatch narrows each alternative by its own pivots",
	"[rule_type_dispatch]"
)
{
	using dispatch_type = rule_type_dispatch<scaling_rule, reject_float16>;

	const std::array<numerical_type, 1> outputs = {
		numerical_type::complex_float16
	};
	const std::array<numerical_type, 2> real_first = {
		numerical_type::float16,
		numerical_type::complex_float16
	};
	const std::array<numerical_type, 2> complex_first = {
		numerical_type::complex_float16,
		numerical_type::float16
	};

	CHECK_FALSE( dispatch_type::is_supported(
		make_span(outputs),
		make_span(real_first)
	) );
	CHECK( dispatch_type::is_supported(
		make_span(outputs),
		make_span(complex_first)
	) );
}
