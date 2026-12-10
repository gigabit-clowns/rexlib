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
#include <rexlib/ops/arithmetic/add_operation.hpp>

#include <cstddef>
#include <cstdint>
#include <functional>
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

/// An arithmetic operation and what its cases need to know about it.
struct arithmetic_subject
{
	std::shared_ptr<const rexlib::operation> operation;
	/// How many element types its type rule admits.
	std::size_t admitted_type_count;
	/// The domain of each input of a type: what the operation defines.
	std::function<std::vector<value_domain>(numerical_type)> make_domains;
	/// How closely each output of a type agrees with the CPU's.
	std::function<std::vector<tolerance>(numerical_type)> make_tolerances;
};

/// The subjects: every arithmetic operation the plugin has a program for.
std::vector<arithmetic_subject> make_subjects()
{
	// A sum is correctly rounded on both sides, part by part.
	const auto anywhere = [] (std::size_t input_count)
	{
		return [input_count] (numerical_type)
		{
			return std::vector<value_domain>(input_count);
		};
	};
	const auto exactly = [] (std::size_t output_count)
	{
		return [output_count] (numerical_type)
		{
			return std::vector<tolerance>(output_count);
		};
	};

	return {
		{
			std::make_shared<ops::add_operation>(),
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

/// Make the case of an operation on inputs of a type and of given extents,
/// one per input.
differential_case make_case(
	const arithmetic_subject &subject,
	numerical_type type,
	const std::vector<shape_type> &shapes
)
{
	std::vector<operand_specification> inputs;
	for (const auto &shape : shapes)
	{
		inputs.emplace_back(shape, type);
	}

	return differential_case(
		subject.operation,
		std::move(inputs),
		subject.make_domains(type),
		subject.make_tolerances(type)
	);
}

/// Make the case of an operation on inputs that all have the same extents.
differential_case make_case(
	const arithmetic_subject &subject,
	numerical_type type,
	const shape_type &shape
)
{
	return make_case(
		subject,
		type,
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

/// Check whether an operation admits a type among those of a list.
bool is_among(numerical_type type, const std::vector<numerical_type> &types)
{
	for (const auto candidate : types)
	{
		if (candidate == type)
		{
			return true;
		}
	}

	return false;
}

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
		for (const auto type : types)
		{
			for (const auto &shapes :
				make_swept_shapes(get_input_count(subject)))
			{
				const auto test = make_case(subject, type, shapes);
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
		const auto types = list_admitted_types(subject);

		std::size_t compared = 0;
		for (const auto type : sampled_types)
		{
			if (!is_among(type, types))
			{
				continue;
			}

			// The outputs the operation deduces for inputs of the larger
			// extents, given to it with inputs of the smaller ones.
			const auto deduced = make_case(subject, type, shape_type{ 3, 5 });
			const auto outputs = deduced.get_outputs();
			const differential_case test(
				subject.operation,
				std::vector<operand_specification>(
					outputs.begin(),
					outputs.end()
				),
				std::vector<operand_specification>(
					get_input_count(subject),
					operand_specification({ 5 }, type)
				),
				subject.make_domains(type),
				subject.make_tolerances(type)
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
		const auto types = list_admitted_types(subject);

		std::size_t compared = 0;
		for (const auto type : sampled_types)
		{
			if (!is_among(type, types))
			{
				continue;
			}

			const auto long_test = make_case(subject, type, long_extents);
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

			const auto wide_test = make_case(subject, type, wide_extents);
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

			const auto deep_test = make_case(subject, type, deep_extents);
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
		for (const auto type : list_admitted_types(subject))
		{
			const auto test = make_case(subject, type, shape_type{ 4, 3, 5 });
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
		for (const auto type : list_admitted_types(subject))
		{
			// What the operation defines of the notable values.
			auto domains = subject.make_domains(type);
			for (auto &domain : domains)
			{
				domain = value_domain::make_notable().intersect(domain);
			}
			const std::vector<numerical_type> types(
				get_input_count(subject),
				type
			);
			const auto test = cuda::make_notable_case(
				subject.operation,
				make_span(types),
				std::move(domains),
				subject.make_tolerances(type)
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
