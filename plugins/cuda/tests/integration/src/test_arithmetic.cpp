// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "differential/check_agreement.hpp"
#include "differential/differential_case.hpp"
#include "differential/differential_run.hpp"
#include "differential/notable_case.hpp"
#include "differential/operand_placement.hpp"
#include "differential/placement_assignment.hpp"
#include "differential/placement_sweep.hpp"
#include "differential/tolerance.hpp"
#include "differential/value_domain.hpp"
#include "test_fixture.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/operation/operand_specification.hpp>
#include <rexlib/core/operation/operation.hpp>
#include <rexlib/core/operation/operation_arity.hpp>
#include <rexlib/core/operation/operation_descriptor.hpp>
#include <rexlib/core/operation/operation_signature.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/ops/arithmetic/abs_operation.hpp>
#include <rexlib/ops/arithmetic/add_operation.hpp>
#include <rexlib/ops/arithmetic/divide_operation.hpp>
#include <rexlib/ops/arithmetic/divmod_operation.hpp>
#include <rexlib/ops/arithmetic/floor_divide_operation.hpp>
#include <rexlib/ops/arithmetic/modulo_operation.hpp>
#include <rexlib/ops/arithmetic/multiply_operation.hpp>
#include <rexlib/ops/arithmetic/negate_operation.hpp>
#include <rexlib/ops/arithmetic/sign_operation.hpp>
#include <rexlib/ops/arithmetic/subtract_operation.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using namespace rexlib;
using rexlib::cuda::differential_case;
using rexlib::cuda::differential_run;
using rexlib::cuda::operand_placement;
using rexlib::cuda::placement_assignment;
using rexlib::cuda::tolerance;
using rexlib::cuda::value_domain;

namespace
{

using placement_layout = operand_placement::layout;
using placement_memory = operand_placement::memory;
using shape_type = std::vector<std::size_t>;

constexpr auto type_count = static_cast<std::size_t>(numerical_type::count);

/// The memories of the device's context; an arithmetic operation does not
/// reach the CPU's.
const std::vector<placement_memory> device_memories = {
	placement_memory::device,
	placement_memory::host,
};

/// The domain of each input of a case.
using domain_set = std::vector<value_domain>;

/// An arithmetic operation and what its cases need to know about it.
struct arithmetic_subject
{
	std::shared_ptr<const rexlib::operation> operation;
	/// How many element types its type rule admits.
	std::size_t admitted_type_count;
	/// The inputs of a type the operation defines a result for, as sets of
	/// domains that cover them together.
	std::function<std::vector<domain_set>(numerical_type)> make_domain_sets;
	/// How closely each output of a type agrees with the CPU's.
	std::function<std::vector<tolerance>(numerical_type)> make_tolerances;
};

bool is_complex(numerical_type type) noexcept
{
	return get_category(type) == numerical_type_category::complex;
}

bool is_inexact(numerical_type type) noexcept
{
	return
		is_complex(type) ||
		get_category(type) == numerical_type_category::floating_point;
}

/// Every value of each of a number of inputs.
std::vector<domain_set> make_whole_domains(std::size_t input_count)
{
	return { domain_set(input_count) };
}

/// The dividends and divisors of a type an operation defines a quotient
/// for: all of them but, among integers, a divisor that is zero and the
/// lowest value over minus one, whose quotient the type cannot hold.
std::vector<domain_set> make_division_domains(numerical_type type)
{
	if (is_inexact(type))
	{
		return make_whole_domains(2);
	}

	const auto range = value_domain::make_type_range(type);
	const auto low = range.get_low();
	// The double after the greatest value of the range, which for 64 bit
	// integers is below the greatest of the type: no value lies between.
	const auto high = std::nextafter(
		range.get_high(),
		std::numeric_limits<double>::infinity()
	);
	std::vector<domain_set> result = {
		{ value_domain(low, high), value_domain(1.0, high) },
	};
	if (low < 0.0)
	{
		// The value after the lowest one: the next integer or, where
		// doubles lie further apart than integers, the next double.
		const auto after_low = std::max(low + 1.0, std::nextafter(low, 0.0));
		result.push_back(
			{ value_domain(after_low, high), value_domain(low, -1.0) }
		);
		result.push_back(
			{ value_domain(low, low), value_domain(low, -2.0) }
		);
	}

	return result;
}

/// The subjects: every arithmetic operation the plugin has a program for.
std::vector<arithmetic_subject> make_subjects()
{
	const auto anywhere = [] (std::size_t input_count)
	{
		return [input_count] (numerical_type)
		{
			return make_whole_domains(input_count);
		};
	};
	const auto exactly = [] (std::size_t output_count)
	{
		return [output_count] (numerical_type)
		{
			return std::vector<tolerance>(output_count);
		};
	};
	// One output that is exact unless its inputs are complex, when its
	// bound is that of their precision.
	const auto exactly_unless_complex = [] (
		tolerance half_bound,
		tolerance single_bound,
		tolerance double_bound
	)
	{
		return [half_bound, single_bound, double_bound] (numerical_type type)
		{
			switch (type)
			{
			case numerical_type::complex_float16:
				return std::vector<tolerance>(1, half_bound);
			case numerical_type::complex_float32:
				return std::vector<tolerance>(1, single_bound);
			case numerical_type::complex_float64:
				return std::vector<tolerance>(1, double_bound);
			default:
				return std::vector<tolerance>(1);
			}
		};
	};

	// Below, u is half an epsilon: the greatest relative error of one
	// rounding. Every bound is to first order in u and for results that
	// neither overflow nor underflow.
	//
	// Half precision is computed in single precision on both sides and
	// rounded once. Their single precision results are much closer than
	// half an ULP of half precision, so each part of the two differs by
	// one ULP at most: an epsilon of the modulus, and the square root of
	// two of them where both parts are subnormal.
	const auto half_parts = tolerance::make_within_modulus(2);

	// The modulus is a hypot. glibc's is within 1 ULP, and NVIDIA
	// documents 3 ULP for hypotf and 2 ULP for hypot.
	const auto modulus = exactly_unless_complex(
		tolerance::make_within_ulps(1),
		tolerance::make_within_ulps(4),
		tolerance::make_within_ulps(3)
	);

	// A sign is the value over its modulus, part by part. Moduli k ULP
	// apart are within k epsilons of each other in proportion, and so are
	// the quotients, which a rounding on each side takes one epsilon
	// further.
	const auto direction = exactly_unless_complex(
		half_parts,
		tolerance::make_within_modulus(5),
		tolerance::make_within_modulus(4)
	);

	// The parts of a product are ac - bd and ad + bc. Each carries at most
	// u of each of its two products and u of itself, and less where the
	// compiler fuses a product into the sum, as nvcc may: together,
	// (1 + sqrt(2)) u of the modulus, since the modulus of
	// (|ac| + |bd|, |ad| + |bc|) is at most sqrt(2) |z| |w|. Two results
	// are then within 2 (1 + sqrt(2)) u, which is 2.41 epsilons.
	const auto product = exactly_unless_complex(
		half_parts,
		tolerance::make_within_modulus(3),
		tolerance::make_within_modulus(3)
	);

	// The device divides as z conj(w) / |w|^2: a product, (1 + sqrt(2)) u;
	// a sum of squares, 2 u; and a division, u. libgcc divides by Smith's
	// method, (a r + b, b r - a) / (c r + d) with r = c / d where
	// |c| < |d|: 2 u |r| of each part of the numerator, which is sqrt(2) u
	// of its modulus at most, and u of its sum; 2 u of the denominator;
	// and u of the division. Either is within (4 + sqrt(2)) u, so two
	// results are within 2 (4 + sqrt(2)) u, which is 5.41 epsilons.
	const auto quotient = exactly_unless_complex(
		half_parts,
		tolerance::make_within_modulus(6),
		tolerance::make_within_modulus(6)
	);

	return {
		{
			std::make_shared<ops::abs_operation>(),
			14,
			anywhere(1),
			modulus,
		},
		{
			std::make_shared<ops::add_operation>(),
			16,
			anywhere(2),
			exactly(1),
		},
		{
			std::make_shared<ops::divide_operation>(),
			15,
			make_division_domains,
			quotient,
		},
		{
			std::make_shared<ops::divmod_operation>(),
			12,
			make_division_domains,
			exactly(2),
		},
		{
			std::make_shared<ops::floor_divide_operation>(),
			12,
			make_division_domains,
			exactly(1),
		},
		{
			std::make_shared<ops::modulo_operation>(),
			12,
			make_division_domains,
			exactly(1),
		},
		{
			std::make_shared<ops::multiply_operation>(),
			16,
			anywhere(2),
			product,
		},
		{
			std::make_shared<ops::negate_operation>(),
			10,
			anywhere(1),
			exactly(1),
		},
		{
			std::make_shared<ops::sign_operation>(),
			14,
			anywhere(1),
			direction,
		},
		{
			std::make_shared<ops::subtract_operation>(),
			16,
			anywhere(2),
			exactly(1),
		},
	};
}

std::size_t get_input_count(const arithmetic_subject &subject)
{
	return subject.operation->get_signature().get_arity().get_input_count();
}

std::string get_name(const arithmetic_subject &subject)
{
	return std::string(subject.operation->get_descriptor().get_name());
}

/// Tell whether the type rule of an operation admits a type for its inputs.
bool admits(const arithmetic_subject &subject, numerical_type type)
{
	const auto &operation = *subject.operation;
	const auto arity = operation.get_signature().get_arity();
	std::vector<operand_specification> outputs(arity.get_output_count());
	const std::vector<operand_specification> inputs(
		arity.get_input_count(),
		operand_specification({}, type)
	);
	try
	{
		operation.get_signature().deduce(
			operation.get_descriptor(),
			make_span(outputs),
			make_span(inputs)
		);
	}
	catch (const std::invalid_argument&)
	{
		return false;
	}

	return true;
}

/// The types the type rule of an operation admits.
std::vector<numerical_type> list_admitted_types(
	const arithmetic_subject &subject
)
{
	std::vector<numerical_type> result;
	for (std::size_t type = 0; type < type_count; ++type)
	{
		if (admits(subject, static_cast<numerical_type>(type)))
		{
			result.push_back(static_cast<numerical_type>(type));
		}
	}

	return result;
}

/// The inputs of the cases of an operation: their element type and one of
/// the sets of domains the operation is defined in.
struct input_kind
{
	numerical_type type;
	domain_set domains;
};

/// The inputs of an operation: every set of domains of each type of a list
/// that its type rule admits.
std::vector<input_kind> list_input_kinds(
	const arithmetic_subject &subject,
	const std::vector<numerical_type> &types
)
{
	std::vector<input_kind> result;
	for (const auto type : types)
	{
		if (!admits(subject, type))
		{
			continue;
		}

		for (auto &domains : subject.make_domain_sets(type))
		{
			result.push_back({ type, std::move(domains) });
		}
	}

	return result;
}

/// Make the case of an operation on inputs of given extents, one per
/// input.
differential_case make_case(
	const arithmetic_subject &subject,
	const input_kind &kind,
	const std::vector<shape_type> &shapes
)
{
	std::vector<operand_specification> inputs;
	for (const auto &shape : shapes)
	{
		inputs.emplace_back(shape, kind.type);
	}

	return differential_case(
		subject.operation,
		std::move(inputs),
		kind.domains,
		subject.make_tolerances(kind.type)
	);
}

/// Make the case of an operation on inputs that all have the same extents.
differential_case make_case(
	const arithmetic_subject &subject,
	const input_kind &kind,
	const shape_type &shape
)
{
	return make_case(
		subject,
		kind,
		std::vector<shape_type>(get_input_count(subject), shape)
	);
}

/// The extents of the inputs of the cases that sweep the layouts: no axes,
/// no elements, three axes and, with two inputs, either one broadcast along
/// an axis and against a single element, which a kernel walks as one axis.
std::vector<std::vector<shape_type>> make_swept_shapes(
	std::size_t input_count
)
{
	std::vector<std::vector<shape_type>> result;
	for (const auto &shape : { shape_type{}, { 0, 4 }, { 4, 3, 5 } })
	{
		result.emplace_back(input_count, shape);
	}
	if (input_count == 2)
	{
		result.push_back({ { 3, 5 }, { 5 } });
		result.push_back({ { 5 }, { 3, 5 } });
		result.push_back({ { 3, 5 }, {} });
		result.push_back({ {}, { 3, 5 } });
	}

	return result;
}

/// A few types, one of each size of element.
const std::vector<numerical_type> sampled_types = {
	numerical_type::uint8,
	numerical_type::float16,
	numerical_type::int32,
	numerical_type::float64,
	numerical_type::complex_float64,
};

} // anonymous namespace

TEST_CASE(
	"the arithmetic operations should agree with the CPU on every type, "
	"wherever their operands lie",
	"[cuda][arithmetic]"
)
{
	const cuda::cuda_fixture fixture;
	if (!fixture.has_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const differential_run runner(
		fixture.get_cpu_context(),
		fixture.get_context()
	);
	std::uint64_t seed = 1;
	for (const auto &subject : make_subjects())
	{
		INFO( get_name(subject) );
		const auto types = list_admitted_types(subject);
		CHECK( types.size() == subject.admitted_type_count );

		std::size_t compared = 0;
		for (const auto &kind : list_input_kinds(subject, types))
		{
			for (const auto &shapes :
				make_swept_shapes(get_input_count(subject)))
			{
				const auto test = make_case(subject, kind, shapes);
				const auto assignments =
					cuda::make_layout_sweep(test, make_span(device_memories));

				compared += cuda::check_agreement(
					runner,
					test,
					make_span(assignments),
					seed
				);
				seed += assignments.size();
			}
		}

		CHECK( compared > 0 );
	}
}

TEST_CASE(
	"the arithmetic operations should agree with the CPU when an output is "
	"larger than what their inputs broadcast to",
	"[cuda][arithmetic]"
)
{
	const cuda::cuda_fixture fixture;
	if (!fixture.has_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const differential_run runner(
		fixture.get_cpu_context(),
		fixture.get_context()
	);
	std::uint64_t seed = 1;
	for (const auto &subject : make_subjects())
	{
		INFO( get_name(subject) );

		std::size_t compared = 0;
		for (const auto &kind : list_input_kinds(subject, sampled_types))
		{
			// The outputs the operation deduces for inputs of the larger
			// extents, given to it with inputs of the smaller ones.
			const auto deduced = make_case(subject, kind, shape_type{ 3, 5 });
			const auto outputs = deduced.get_outputs();
			const differential_case test(
				subject.operation,
				std::vector<operand_specification>(
					outputs.begin(),
					outputs.end()
				),
				std::vector<operand_specification>(
					get_input_count(subject),
					operand_specification({ 5 }, kind.type)
				),
				kind.domains,
				subject.make_tolerances(kind.type)
			);
			const std::vector<placement_assignment> assignments = {
				cuda::make_uniform_assignment(
					test,
					operand_placement(
						placement_layout::contiguous,
						placement_memory::device
					)
				),
				cuda::make_uniform_assignment(
					test,
					operand_placement(
						placement_layout::strided,
						placement_memory::host
					)
				),
			};

			compared += cuda::check_agreement(
				runner,
				test,
				make_span(assignments),
				seed
			);
			seed += assignments.size();
		}

		CHECK( compared > 0 );
	}
}

TEST_CASE(
	"the arithmetic operations should agree with the CPU on arrays that "
	"fill the grid and on axes beyond a kernel's",
	"[cuda][arithmetic]"
)
{
	const cuda::cuda_fixture fixture;
	if (!fixture.has_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const differential_run runner(
		fixture.get_cpu_context(),
		fixture.get_context()
	);
	// More elements than the grid of a launch has threads, so that a thread
	// takes several, along one axis and along two that do not merge; and
	// more axes than a kernel walks, none of which merge when they
	// alternate, so that the host walks the rest.
	const shape_type long_extents = { std::size_t(1) << 17 };
	const shape_type wide_extents = { std::size_t(1) << 9, std::size_t(1) << 9 };
	const shape_type deep_extents(17, 2);
	std::uint64_t seed = 1;
	for (const auto &subject : make_subjects())
	{
		INFO( get_name(subject) );

		std::size_t compared = 0;
		for (const auto &kind : list_input_kinds(subject, sampled_types))
		{
			const auto long_test = make_case(subject, kind, long_extents);
			const std::vector<placement_assignment> long_assignments = {
				cuda::make_uniform_assignment(
					long_test,
					operand_placement(
						placement_layout::contiguous,
						placement_memory::device
					)
				),
				cuda::make_uniform_assignment(
					long_test,
					operand_placement(
						placement_layout::strided,
						placement_memory::device
					)
				),
			};
			compared += cuda::check_agreement(
				runner,
				long_test,
				make_span(long_assignments),
				seed
			);
			seed += long_assignments.size();

			const auto wide_test = make_case(subject, kind, wide_extents);
			const std::vector<placement_assignment> wide_assignments = {
				cuda::make_uniform_assignment(
					wide_test,
					operand_placement(
						placement_layout::strided,
						placement_memory::device
					)
				),
			};
			compared += cuda::check_agreement(
				runner,
				wide_test,
				make_span(wide_assignments),
				seed
			);
			seed += wide_assignments.size();

			const auto deep_test = make_case(subject, kind, deep_extents);
			std::vector<placement_assignment> deep_assignments;
			for (const auto memory : device_memories)
			{
				deep_assignments.push_back(
					cuda::make_uniform_assignment(
						deep_test,
						operand_placement(placement_layout::alternating, memory)
					)
				);
			}
			compared += cuda::check_agreement(
				runner,
				deep_test,
				make_span(deep_assignments),
				seed
			);
			seed += deep_assignments.size();
		}

		CHECK( compared > 0 );
	}
}

TEST_CASE(
	"the arithmetic operations should agree with the CPU when they write "
	"where they read",
	"[cuda][arithmetic]"
)
{
	const cuda::cuda_fixture fixture;
	if (!fixture.has_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const differential_run runner(
		fixture.get_cpu_context(),
		fixture.get_context()
	);
	const std::vector<operand_placement> placements = {
		operand_placement(
			placement_layout::contiguous,
			placement_memory::device
		),
		operand_placement(placement_layout::strided, placement_memory::host),
		operand_placement(
			placement_layout::alternating,
			placement_memory::device
		),
	};
	std::uint64_t seed = 1;
	for (const auto &subject : make_subjects())
	{
		INFO( get_name(subject) );

		std::size_t compared = 0;
		for (const auto &kind :
			list_input_kinds(subject, list_admitted_types(subject)))
		{
			const auto test = make_case(subject, kind, shape_type{ 4, 3, 5 });
			for (const auto &placement : placements)
			{
				const auto assignments =
					cuda::make_in_place_assignments(test, placement);

				compared += cuda::check_agreement(
					runner,
					test,
					make_span(assignments),
					seed
				);
				seed += assignments.size();
			}
		}

		CHECK( compared > 0 );
	}
}

TEST_CASE(
	"the arithmetic operations should agree with the CPU on every "
	"combination of the notable values of their types",
	"[cuda][arithmetic]"
)
{
	const cuda::cuda_fixture fixture;
	if (!fixture.has_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const differential_run runner(
		fixture.get_cpu_context(),
		fixture.get_context()
	);
	std::uint64_t seed = 1;
	for (const auto &subject : make_subjects())
	{
		INFO( get_name(subject) );

		std::size_t compared = 0;
		for (const auto &kind :
			list_input_kinds(subject, list_admitted_types(subject)))
		{
			// What the operation defines of the notable values.
			auto domains = kind.domains;
			for (auto &domain : domains)
			{
				domain = value_domain::make_notable().intersect(domain);
			}
			const std::vector<numerical_type> types(
				get_input_count(subject),
				kind.type
			);
			const auto test = cuda::make_notable_case(
				subject.operation,
				make_span(types),
				std::move(domains),
				subject.make_tolerances(kind.type)
			);
			const std::vector<placement_assignment> assignments = {
				cuda::make_uniform_assignment(
					test,
					operand_placement(
						placement_layout::contiguous,
						placement_memory::device
					)
				),
			};

			compared += cuda::check_agreement(
				runner,
				test,
				make_span(assignments),
				seed
			);
			seed += assignments.size();
		}

		CHECK( compared > 0 );
	}
}
