// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "differential/check_agreement.hpp"
#include "differential/differential_case.hpp"
#include "differential/differential_run.hpp"
#include "differential/notable_values.hpp"
#include "differential/operand_placement.hpp"
#include "differential/output_placement.hpp"
#include "differential/placement_assignment.hpp"
#include "differential/placement_sweep.hpp"
#include "differential/value_domain.hpp"
#include "linalg/cross_tolerance.hpp"
#include "reduction/matrix_product_tolerance.hpp"
#include "reduction/reduction_lines.hpp"
#include "reduction/vecdot_tolerance.hpp"
#include "test_fixture.hpp"

#include <rexlib/core/exceptions/unsupported_operation_error.hpp>
#include <rexlib/core/hardware/memory_resource_affinity.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/ndarray/array_descriptor.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/operation/operand_specification.hpp>
#include <rexlib/core/operation/operation.hpp>
#include <rexlib/core/operation/operation_signature.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/functional/creation.hpp>
#include <rexlib/functional/linalg.hpp>
#include <rexlib/functional/transfer.hpp>
#include <rexlib/ops/linalg/cross_operation.hpp>
#include <rexlib/ops/linalg/matmul_operation.hpp>
#include <rexlib/ops/linalg/matvec_operation.hpp>
#include <rexlib/ops/linalg/vecdot_operation.hpp>
#include <rexlib/ops/linalg/vecmat_operation.hpp>
#include <rexlib/ops/parameters/axis_list.hpp>
#include <rexlib/ops/parameters/axis_selection.hpp>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <vector>

using namespace rexlib;
using rexlib::cuda::differential_case;
using rexlib::cuda::differential_run;
using rexlib::cuda::matrix_product_form;
using rexlib::cuda::operand_placement;
using rexlib::cuda::output_placement;
using rexlib::cuda::placement_assignment;
using rexlib::cuda::value_domain;

namespace
{

using placement_layout = operand_placement::layout;
using placement_memory = operand_placement::memory;
using shape_type = std::vector<std::size_t>;

/// The memories of the device's context.
const std::vector<placement_memory> device_memories = {
	placement_memory::device,
	placement_memory::host,
};

/// A contraction: the extents of each operand, and the axis contracted,
/// of the larger rank.
struct contraction
{
	shape_type left;
	shape_type right;
	std::size_t axis;
};

/// A contraction of large operands, in one layout.
struct large_contraction
{
	contraction shapes;
	placement_layout layout;
};

/// The types vecdot takes, from its signature.
std::vector<numerical_type> list_admitted_types()
{
	const ops::vecdot_operation operation(ops::axis_list{ 0 }, false);
	std::vector<numerical_type> result;
	for (std::size_t value = 0;
		value < static_cast<std::size_t>(numerical_type::count); ++value)
	{
		const auto type = static_cast<numerical_type>(value);
		std::vector<operand_specification> outputs(1);
		std::vector<operand_specification> inputs = {
			operand_specification({ 2 }, type),
			operand_specification({ 2 }, type),
		};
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
			continue;
		}
		result.push_back(type);
	}
	return result;
}

/// The case of a contraction of two operands of a type.
differential_case make_case(
	numerical_type type,
	const contraction &shapes,
	const value_domain &domain
)
{
	return differential_case(
		std::make_shared<ops::vecdot_operation>(
			ops::axis_list{ shapes.axis },
			false
		),
		{
			operand_specification(shapes.left, type),
			operand_specification(shapes.right, type),
		},
		{ domain, domain },
		{ cuda::make_vecdot_tolerance(type, shapes.axis) }
	);
}

/// The assignment of every operand in a layout, in device memory.
placement_assignment place_uniformly(
	const differential_case &test,
	placement_layout layout
)
{
	return cuda::make_uniform_assignment(
		test,
		operand_placement(layout, placement_memory::device)
	);
}

/// Check that every contraction agrees for every type vecdot takes, with
/// the assignments a maker gives for each case.
template <typename MakeAssignments>
void check_contractions(
	const differential_run &runner,
	const std::vector<numerical_type> &types,
	const std::vector<contraction> &contractions,
	const value_domain &domain,
	MakeAssignments make_assignments
)
{
	std::uint64_t seed = 1;
	for (const auto type : types)
	{
		INFO( to_string(type) );
		std::size_t compared = 0;
		for (const auto &shapes : contractions)
		{
			const auto test = make_case(type, shapes, domain);
			const auto assignments = make_assignments(test);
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

/// The types cross takes, from its signature.
std::vector<numerical_type> list_cross_types()
{
	const ops::cross_operation operation(
		ops::axis_selection(ops::axis_list{ 0 })
	);
	std::vector<numerical_type> result;
	for (std::size_t value = 0;
		value < static_cast<std::size_t>(numerical_type::count); ++value)
	{
		const auto type = static_cast<numerical_type>(value);
		std::vector<operand_specification> outputs(1);
		std::vector<operand_specification> inputs = {
			operand_specification({ 3 }, type),
			operand_specification({ 3 }, type),
		};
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
			continue;
		}
		result.push_back(type);
	}
	return result;
}

/// The case of a cross product of two operands of a type, along the axis
/// of the components, of the larger rank.
differential_case make_cross_case(
	numerical_type type,
	const contraction &shapes,
	const value_domain &domain
)
{
	return differential_case(
		std::make_shared<ops::cross_operation>(
			ops::axis_selection(ops::axis_list{ shapes.axis })
		),
		{
			operand_specification(shapes.left, type),
			operand_specification(shapes.right, type),
		},
		{ domain, domain },
		{ cuda::make_cross_tolerance(type, shapes.axis) }
	);
}

/// Check that every cross product agrees for every type cross takes, with
/// the assignments a maker gives for each case.
template <typename MakeAssignments>
void check_cross_products(
	const differential_run &runner,
	const std::vector<contraction> &products,
	const value_domain &domain,
	MakeAssignments make_assignments
)
{
	std::uint64_t seed = 1;
	for (const auto type : list_cross_types())
	{
		INFO( to_string(type) );
		std::size_t compared = 0;
		for (const auto &shapes : products)
		{
			const auto test = make_cross_case(type, shapes, domain);
			const auto assignments = make_assignments(test);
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

/// A matrix product: which operands are matrices, and their extents.
struct matrix_product
{
	matrix_product_form form;
	shape_type left;
	shape_type right;
};

/// A matrix product of large operands, in one layout.
struct large_matrix_product
{
	matrix_product shapes;
	placement_layout layout;
};

/// The forms of the three matrix products.
const std::vector<matrix_product_form> matrix_product_forms = {
	matrix_product_form::matrix_matrix,
	matrix_product_form::matrix_vector,
	matrix_product_form::vector_matrix,
};

/// The name of the operation of a form.
const char* get_name(matrix_product_form form)
{
	switch (form)
	{
	case matrix_product_form::matrix_matrix:
		return "matmul";
	case matrix_product_form::matrix_vector:
		return "matvec";
	case matrix_product_form::vector_matrix:
		return "vecmat";
	}
	return "";
}

/// The operation of a form.
std::shared_ptr<const operation> make_matrix_product_operation(
	matrix_product_form form
)
{
	switch (form)
	{
	case matrix_product_form::matrix_matrix:
		return std::make_shared<ops::matmul_operation>();
	case matrix_product_form::matrix_vector:
		return std::make_shared<ops::matvec_operation>();
	case matrix_product_form::vector_matrix:
		return std::make_shared<ops::vecmat_operation>();
	}
	return nullptr;
}

/// The types the signature of a matrix product takes, with each operand
/// of its least rank.
std::vector<numerical_type> list_matrix_product_types(
	matrix_product_form form
)
{
	const auto operation = make_matrix_product_operation(form);
	const auto left = form == matrix_product_form::vector_matrix ?
		shape_type{ 2 } :
		shape_type{ 2, 2 };
	const auto right = form == matrix_product_form::matrix_vector ?
		shape_type{ 2 } :
		shape_type{ 2, 2 };
	std::vector<numerical_type> result;
	for (std::size_t value = 0;
		value < static_cast<std::size_t>(numerical_type::count); ++value)
	{
		const auto type = static_cast<numerical_type>(value);
		std::vector<operand_specification> outputs(1);
		std::vector<operand_specification> inputs = {
			operand_specification(left, type),
			operand_specification(right, type),
		};
		try
		{
			operation->get_signature().deduce(
				operation->get_descriptor(),
				make_span(outputs),
				make_span(inputs)
			);
		}
		catch (const std::invalid_argument&)
		{
			continue;
		}
		result.push_back(type);
	}
	return result;
}

/// Check whether a type is a half or a complex of halves.
bool is_half(numerical_type type)
{
	return type == numerical_type::float16 ||
		type == numerical_type::complex_float16;
}

/// The types both devices multiply: the signature's but the halves,
/// which the CPU's products do not take.
std::vector<numerical_type> list_multiplied_types(matrix_product_form form)
{
	std::vector<numerical_type> result;
	for (const auto type : list_matrix_product_types(form))
	{
		if (!is_half(type))
		{
			result.push_back(type);
		}
	}
	return result;
}

/// The case of a matrix product of a type.
differential_case make_matrix_product_case(
	numerical_type type,
	const matrix_product &shapes,
	const value_domain &domain
)
{
	return differential_case(
		make_matrix_product_operation(shapes.form),
		{
			operand_specification(shapes.left, type),
			operand_specification(shapes.right, type),
		},
		{ domain, domain },
		{ cuda::make_matrix_product_tolerance(type, shapes.form) }
	);
}

/// A matrix product in which the notable values of each operand, laid out
/// in row-major order, meet each other: with one term every value of the
/// left meets every value of the right.
matrix_product make_notable_product(
	matrix_product_form form,
	std::size_t count,
	std::size_t terms
)
{
	switch (form)
	{
	case matrix_product_form::matrix_matrix:
		return { form, { count, terms }, { terms, count } };
	case matrix_product_form::matrix_vector:
		return { form, { count, 1, 1, terms }, { count, terms } };
	case matrix_product_form::vector_matrix:
		return { form, { count, 1, terms }, { count, terms, 1 } };
	}
	return { form, {}, {} };
}

/// Check that every matrix product agrees for every type both devices
/// multiply, with the assignments a maker gives for each case; a domain
/// maker gives the values of each type.
template <typename MakeDomain, typename MakeAssignments>
void check_matrix_products(
	const differential_run &runner,
	const std::vector<matrix_product> &products,
	MakeDomain make_domain,
	MakeAssignments make_assignments
)
{
	std::uint64_t seed = 1;
	for (const auto form : matrix_product_forms)
	{
		INFO( get_name(form) );
		for (const auto type : list_multiplied_types(form))
		{
			INFO( to_string(type) );
			const auto domain = make_domain(type);
			std::size_t compared = 0;
			for (const auto &shapes : products)
			{
				if (shapes.form != form)
				{
					continue;
				}
				const auto test =
					make_matrix_product_case(type, shapes, domain);
				const auto assignments = make_assignments(test);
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
}

} // anonymous namespace

TEST_CASE(
	"vecdot should take the arithmetic types",
	"[cuda][linalg][vecdot]"
)
{
	// The four signed and four unsigned integers, three floating point and
	// three complex types.
	CHECK( list_admitted_types().size() == 14 );
}

TEST_CASE(
	"vecdot should agree with the CPU on every type, along every axis and "
	"broadcast, wherever its operands lie",
	"[cuda][linalg][vecdot]"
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
	const std::vector<contraction> contractions = {
		// Equal stacks, along the last axis, the first and a middle one.
		{ { 5, 4 }, { 5, 4 }, 1 },
		{ { 5, 4 }, { 5, 4 }, 0 },
		{ { 6, 5, 4 }, { 6, 5, 4 }, 1 },
		// A vector broadcast on either side, and a stack of lower rank.
		{ { 6, 5, 4 }, { 4 }, 2 },
		{ { 4 }, { 6, 5, 4 }, 2 },
		{ { 6, 5, 4 }, { 5, 4 }, 1 },
		// The batch broadcast in both directions.
		{ { 6, 1, 4 }, { 1, 5, 4 }, 2 },
		// One pair, two pairs and long lines.
		{ { 5, 1 }, { 5, 1 }, 1 },
		{ { 5, 2 }, { 5, 2 }, 1 },
		{ { 3, 1000 }, { 3, 1000 }, 1 },
		{ { 1000, 3 }, { 1000, 3 }, 0 },
	};
	check_contractions(
		runner,
		list_admitted_types(),
		contractions,
		value_domain(),
		[] (const differential_case &test)
		{
			return cuda::make_layout_sweep(test, make_span(device_memories));
		}
	);
}

TEST_CASE(
	"vecdot should agree with the CPU over an axis without elements",
	"[cuda][linalg][vecdot]"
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
	const std::vector<contraction> contractions = {
		// Zeros, one per row.
		{ { 3, 0 }, { 3, 0 }, 1 },
		{ { 0 }, { 0 }, 0 },
		// No output at all.
		{ { 0, 3 }, { 0, 3 }, 1 },
	};
	check_contractions(
		runner,
		list_admitted_types(),
		contractions,
		value_domain(),
		[] (const differential_case &test)
		{
			return std::vector<placement_assignment>{
				place_uniformly(test, placement_layout::contiguous),
				place_uniformly(test, placement_layout::strided),
			};
		}
	);
}

TEST_CASE(
	"vecdot should agree with the CPU on notable values",
	"[cuda][linalg][vecdot]"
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
	const auto domain = value_domain::make_notable();
	std::uint64_t seed = 1;
	for (const auto type : list_admitted_types())
	{
		INFO( to_string(type) );
		// The notable values repeat along each operand in row-major order,
		// so with a line of one pair every value of the left meets every
		// value of the right, and longer lines add those products to
		// others.
		const auto count = cuda::count_notable_values(type, domain);
		std::size_t compared = 0;
		for (const std::size_t length : { 1, 2, 3 })
		{
			INFO( "lines of " << length );
			const auto test = make_case(
				type,
				{ { count, 1, length }, { 1, count, length }, 2 },
				domain
			);
			const std::vector<placement_assignment> assignments = {
				place_uniformly(test, placement_layout::contiguous),
			};
			compared +=
				cuda::check_agreement(runner, test, make_span(assignments), seed);
			seed += assignments.size();
		}

		CHECK( compared > 0 );
	}
}

TEST_CASE(
	"vecdot should agree with the CPU on large arrays",
	"[cuda][linalg][vecdot]"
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
	// Signs, whose products are signs, so that every fold is exact on both
	// sides and the comparison is: the magnitude of a part stays within
	// 2^24, which for a complex type, two products a part, halves the
	// longest line.
	const auto domain = value_domain::make_signs();
	const std::vector<numerical_type> types = {
		numerical_type::int8,
		numerical_type::int32,
		numerical_type::float16,
		numerical_type::float32,
		numerical_type::float64,
		numerical_type::complex_float32,
	};

	std::uint64_t seed = 1;
	for (const auto type : types)
	{
		INFO( to_string(type) );
		const std::size_t longest =
			get_category(type) == numerical_type_category::complex ?
				std::size_t(1) << 23 :
				std::size_t(1) << 24;
		const std::vector<large_contraction> contractions = {
			// Many outputs, each of a short line.
			{ { { 1U << 22, 4 }, { 1U << 22, 4 }, 1 }, placement_layout::contiguous },
			// Few outputs, each of a long line split across a merge.
			{ { { 1U << 22, 4 }, { 1U << 22, 4 }, 0 }, placement_layout::contiguous },
			// One output of the longest line, contiguous and strided.
			{ { { longest }, { longest }, 0 }, placement_layout::contiguous },
			{ { { longest }, { longest }, 0 }, placement_layout::strided },
			// Lines shared out over a block, against a broadcast vector.
			{ { { 16, 8192 }, { 8192 }, 1 }, placement_layout::contiguous },
			{ { { 4096, 64 }, { 64 }, 1 }, placement_layout::transposed },
		};
		std::size_t compared = 0;
		for (const auto &large : contractions)
		{
			const auto test = make_case(type, large.shapes, domain);
			const std::vector<placement_assignment> assignments = {
				place_uniformly(test, large.layout),
			};
			compared +=
				cuda::check_agreement(runner, test, make_span(assignments), seed);
			seed += assignments.size();
		}

		CHECK( compared == contractions.size() );
	}
}

TEST_CASE(
	"cross should take the arithmetic types",
	"[cuda][linalg][cross]"
)
{
	// The four signed and four unsigned integers, three floating point and
	// three complex types.
	CHECK( list_cross_types().size() == 14 );
}

TEST_CASE(
	"cross should agree with the CPU on every type, along every axis and "
	"broadcast, wherever its operands lie",
	"[cuda][linalg][cross]"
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
	const std::vector<contraction> products = {
		// Equal stacks, along the last axis, the first and a middle one.
		{ { 5, 3 }, { 5, 3 }, 1 },
		{ { 3, 5 }, { 3, 5 }, 0 },
		{ { 4, 3, 2 }, { 4, 3, 2 }, 1 },
		// One pair of vectors.
		{ { 3 }, { 3 }, 0 },
		// A vector broadcast on either side, and a stack of lower rank.
		{ { 6, 5, 3 }, { 3 }, 2 },
		{ { 3 }, { 6, 5, 3 }, 2 },
		{ { 6, 5, 3 }, { 5, 3 }, 2 },
		{ { 2, 3, 5 }, { 3, 5 }, 1 },
		// The batch broadcast in both directions.
		{ { 6, 1, 3 }, { 1, 5, 3 }, 2 },
		// Many vectors, contiguous along their components or apart.
		{ { 1000, 3 }, { 1000, 3 }, 1 },
		{ { 3, 1000 }, { 3, 1000 }, 0 },
	};
	check_cross_products(
		runner,
		products,
		value_domain(),
		[] (const differential_case &test)
		{
			return cuda::make_layout_sweep(test, make_span(device_memories));
		}
	);
}

TEST_CASE(
	"cross should agree with the CPU when its result is written over either "
	"input",
	"[cuda][linalg][cross]"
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
	// Each thread reads both vectors before it writes the result, so a
	// result written over an input is that of a fresh output, as on the
	// CPU.
	const std::vector<contraction> products = {
		{ { 1000, 3 }, { 1000, 3 }, 1 },
		{ { 3, 1000 }, { 3, 1000 }, 0 },
		{ { 4, 3, 5 }, { 4, 3, 5 }, 1 },
	};
	const std::vector<placement_layout> layouts = {
		placement_layout::contiguous,
		placement_layout::strided,
		placement_layout::transposed,
	};
	check_cross_products(
		runner,
		products,
		value_domain(),
		[&layouts] (const differential_case& /*test*/)
		{
			std::vector<placement_assignment> assignments;
			for (const auto layout : layouts)
			{
				const operand_placement placement(
					layout,
					placement_memory::device
				);
				for (const std::size_t input : { 0, 1 })
				{
					assignments.emplace_back(
						std::vector<output_placement>{
							output_placement::make_on_input(input)
						},
						std::vector<operand_placement>{ placement, placement }
					);
				}
			}
			return assignments;
		}
	);
}

TEST_CASE(
	"cross should agree with the CPU over a batch without elements",
	"[cuda][linalg][cross]"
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
	const std::vector<contraction> products = {
		{ { 0, 3 }, { 0, 3 }, 1 },
		{ { 3, 0 }, { 3, 0 }, 0 },
	};
	check_cross_products(
		runner,
		products,
		value_domain(),
		[] (const differential_case &test)
		{
			return std::vector<placement_assignment>{
				place_uniformly(test, placement_layout::contiguous),
				place_uniformly(test, placement_layout::strided),
			};
		}
	);
}

TEST_CASE(
	"cross should agree with the CPU on notable values",
	"[cuda][linalg][cross]"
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
	const auto domain = value_domain::make_notable();
	std::uint64_t seed = 1;
	for (const auto type : list_cross_types())
	{
		INFO( to_string(type) );
		// The notable values repeat along each operand in row-major order,
		// so every vector of the left meets every vector of the right, and
		// every value of either meets several of the other.
		const auto count = cuda::count_notable_values(type, domain);
		const auto test = make_cross_case(
			type,
			{ { count, 1, 3 }, { 1, count, 3 }, 2 },
			domain
		);
		const std::vector<placement_assignment> assignments = {
			place_uniformly(test, placement_layout::contiguous),
			place_uniformly(test, placement_layout::transposed),
		};
		const auto compared =
			cuda::check_agreement(runner, test, make_span(assignments), seed);
		seed += assignments.size();

		CHECK( compared > 0 );
	}
}

TEST_CASE(
	"matmul, matvec and vecmat should take the arithmetic types but the "
	"halves on both devices",
	"[cuda][linalg][matrix_product]"
)
{
	for (const auto form : matrix_product_forms)
	{
		INFO( get_name(form) );
		// The signature takes the fourteen arithmetic types.
		CHECK( list_matrix_product_types(form).size() == 14 );
		CHECK( list_multiplied_types(form).size() == 12 );
	}
}

TEST_CASE(
	"matmul, matvec and vecmat should agree with the CPU on every type, "
	"small core, stack and broadcast, wherever their operands lie",
	"[cuda][linalg][matrix_product]"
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
	constexpr auto mm = matrix_product_form::matrix_matrix;
	constexpr auto mv = matrix_product_form::matrix_vector;
	constexpr auto vm = matrix_product_form::vector_matrix;
	const std::vector<matrix_product> products = {
		// The small cores, alone and in stacks.
		{ mm, { 2, 2 }, { 2, 2 } },
		{ mm, { 3, 3 }, { 3, 3 } },
		{ mm, { 2, 3 }, { 3, 3 } },
		{ mm, { 7, 3, 4 }, { 7, 4, 4 } },
		{ mm, { 7, 4, 4 }, { 7, 4, 4 } },
		{ mv, { 2, 2 }, { 2 } },
		{ mv, { 7, 2, 3 }, { 7, 3 } },
		{ mv, { 7, 3, 4 }, { 7, 4 } },
		{ mv, { 7, 4, 4 }, { 7, 4 } },
		{ vm, { 2 }, { 2, 2 } },
		{ vm, { 7, 3 }, { 7, 3, 3 } },
		{ vm, { 7, 4 }, { 7, 4, 4 } },
		// A core broadcast over a stack, on either side, and stacks
		// broadcast in both directions.
		{ mm, { 7, 3, 4 }, { 4, 4 } },
		{ mm, { 3, 4 }, { 7, 4, 4 } },
		{ mm, { 6, 1, 2, 3 }, { 1, 5, 3, 2 } },
		{ mv, { 7, 4, 4 }, { 4 } },
		{ mv, { 4, 4 }, { 7, 4 } },
		{ mv, { 6, 1, 3, 2 }, { 5, 2 } },
		{ vm, { 7, 4 }, { 4, 3 } },
		{ vm, { 4 }, { 7, 4, 3 } },
		{ vm, { 6, 1, 3 }, { 5, 3, 2 } },
		// One term, one row and one column.
		{ mm, { 5, 3, 1 }, { 5, 1, 4 } },
		{ mm, { 1, 4 }, { 4, 3 } },
		{ mm, { 4, 3 }, { 3, 1 } },
		{ mv, { 5, 3, 1 }, { 5, 1 } },
		{ mv, { 1, 4 }, { 4 } },
		{ vm, { 5, 1 }, { 5, 1, 3 } },
		{ vm, { 4 }, { 4, 1 } },
		// Cores past the small sizes.
		{ mm, { 17, 33 }, { 33, 9 } },
		{ mv, { 9, 70 }, { 70 } },
		{ vm, { 70 }, { 70, 9 } },
	};
	check_matrix_products(
		runner,
		products,
		[] (numerical_type)
		{
			return value_domain();
		},
		[] (const differential_case &test)
		{
			return cuda::make_layout_sweep(test, make_span(device_memories));
		}
	);
}

TEST_CASE(
	"matmul, matvec and vecmat should agree with the CPU over the bounds "
	"of each type, where the integers wrap",
	"[cuda][linalg][matrix_product]"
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
	const std::vector<matrix_product> products = {
		{ matrix_product_form::matrix_matrix, { 5, 3, 4 }, { 5, 4, 3 } },
		{ matrix_product_form::matrix_vector, { 5, 3, 4 }, { 5, 4 } },
		{ matrix_product_form::vector_matrix, { 5, 4 }, { 5, 4, 3 } },
	};
	check_matrix_products(
		runner,
		products,
		[] (numerical_type type)
		{
			const auto category = get_category(type);
			const auto is_inexact =
				category == numerical_type_category::floating_point ||
				category == numerical_type_category::complex;
			return is_inexact ?
				value_domain() :
				value_domain::make_type_range(type);
		},
		[] (const differential_case &test)
		{
			return std::vector<placement_assignment>{
				place_uniformly(test, placement_layout::contiguous),
			};
		}
	);
}

TEST_CASE(
	"matmul, matvec and vecmat should agree with the CPU without elements",
	"[cuda][linalg][matrix_product]"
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
	const std::vector<matrix_product> products = {
		// No terms: zeros.
		{ matrix_product_form::matrix_matrix, { 3, 0 }, { 0, 2 } },
		{ matrix_product_form::matrix_vector, { 3, 0 }, { 0 } },
		{ matrix_product_form::vector_matrix, { 0 }, { 0, 3 } },
		// No output at all.
		{ matrix_product_form::matrix_matrix, { 0, 2, 2 }, { 0, 2, 2 } },
		{ matrix_product_form::matrix_matrix, { 0, 3 }, { 3, 2 } },
		{ matrix_product_form::matrix_vector, { 0, 2, 2 }, { 2 } },
		{ matrix_product_form::vector_matrix, { 3 }, { 3, 0 } },
	};
	check_matrix_products(
		runner,
		products,
		[] (numerical_type)
		{
			return value_domain();
		},
		[] (const differential_case &test)
		{
			return std::vector<placement_assignment>{
				place_uniformly(test, placement_layout::contiguous),
				place_uniformly(test, placement_layout::strided),
			};
		}
	);
}

TEST_CASE(
	"matmul, matvec and vecmat should agree with the CPU on notable values",
	"[cuda][linalg][matrix_product]"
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
	const auto domain = value_domain::make_notable();
	std::uint64_t seed = 1;
	for (const auto form : matrix_product_forms)
	{
		INFO( get_name(form) );
		for (const auto type : list_multiplied_types(form))
		{
			INFO( to_string(type) );
			const auto count = cuda::count_notable_values(type, domain);
			std::size_t compared = 0;
			for (const std::size_t terms : { 1, 2, 3 })
			{
				INFO( terms << " terms" );
				const auto shapes = make_notable_product(form, count, terms);
				const auto test =
					make_matrix_product_case(type, shapes, domain);
				const std::vector<placement_assignment> assignments = {
					place_uniformly(test, placement_layout::contiguous),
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
}

TEST_CASE(
	"matmul, matvec and vecmat should agree with the CPU on large arrays",
	"[cuda][linalg][matrix_product]"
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
	// Signs, whose products are signs, so that every fold is exact on both
	// sides while a part stays within 2^24.
	const auto domain = value_domain::make_signs();
	const std::vector<numerical_type> types = {
		numerical_type::int32,
		numerical_type::float32,
		numerical_type::float64,
		numerical_type::complex_float32,
	};
	constexpr auto mm = matrix_product_form::matrix_matrix;
	constexpr auto mv = matrix_product_form::matrix_vector;
	constexpr auto vm = matrix_product_form::vector_matrix;
	const std::size_t many = 1U << 18;
	const std::size_t longest = 1U << 20;
	const auto contiguous = placement_layout::contiguous;
	const std::vector<large_matrix_product> products = {
		// Many small cores.
		{ { mm, { many, 4, 4 }, { many, 4, 4 } }, contiguous },
		{ { mm, { many, 3, 4 }, { 4, 4 } }, placement_layout::transposed },
		{ { mv, { many, 4, 4 }, { many, 4 } }, contiguous },
		{ { vm, { many, 4 }, { 4, 4 } }, placement_layout::strided },
		// Few outputs, each of a long line split across a merge.
		{ { mv, { 4, longest }, { longest } }, contiguous },
		{ { vm, { longest }, { longest, 4 } }, contiguous },
		// A large square product.
		{ { mm, { 256, 256 }, { 256, 256 } }, contiguous },
	};

	std::uint64_t seed = 1;
	for (const auto type : types)
	{
		INFO( to_string(type) );
		std::size_t compared = 0;
		for (const auto &large : products)
		{
			INFO( get_name(large.shapes.form) );
			const auto test =
				make_matrix_product_case(type, large.shapes, domain);
			const std::vector<placement_assignment> assignments = {
				place_uniformly(test, large.layout),
			};
			compared += cuda::check_agreement(
				runner,
				test,
				make_span(assignments),
				seed
			);
			seed += assignments.size();
		}

		CHECK( compared == products.size() );
	}
}

TEST_CASE(
	"matmul, matvec and vecmat of halves should be unsupported on the "
	"device",
	"[cuda][linalg][matrix_product]"
)
{
	const cuda::cuda_fixture fixture;
	if (!fixture.has_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const auto &context = fixture.get_context();
	for (const auto type :
		{ numerical_type::float16, numerical_type::complex_float16 })
	{
		INFO( to_string(type) );
		const shape_type matrix_extents = { 2, 2 };
		const shape_type vector_extents = { 2 };
		const auto matrix = to_device_copy(
			empty(
				make_contiguous_array_descriptor(
					make_span(matrix_extents),
					type
				),
				memory_resource_affinity::host,
				context
			),
			context
		);
		const auto vector = to_device_copy(
			empty(
				make_contiguous_array_descriptor(
					make_span(vector_extents),
					type
				),
				memory_resource_affinity::host,
				context
			),
			context
		);

		CHECK_THROWS_AS(
			matmul(matrix, matrix, context),
			unsupported_operation_error
		);
		CHECK_THROWS_AS(
			matvec(matrix, vector, context),
			unsupported_operation_error
		);
		CHECK_THROWS_AS(
			vecmat(vector, matrix, context),
			unsupported_operation_error
		);
	}
}
