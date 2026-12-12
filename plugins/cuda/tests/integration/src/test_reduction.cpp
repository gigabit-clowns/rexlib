// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "differential/differential_run.hpp"
#include "reduction/check_reduction_agreement.hpp"
#include "reduction/cumulative_sum_tolerance.hpp"
#include "reduction/logsumexp_tolerance.hpp"
#include "reduction/product_tolerance.hpp"
#include "reduction/reduction_subject.hpp"
#include "reduction/softmax_tolerance.hpp"
#include "reduction/sum_tolerance.hpp"
#include "test_fixture.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/ops/power/softmax_operation.hpp>
#include <rexlib/ops/reduction/all_operation.hpp>
#include <rexlib/ops/reduction/amax_operation.hpp>
#include <rexlib/ops/reduction/amin_operation.hpp>
#include <rexlib/ops/reduction/any_operation.hpp>
#include <rexlib/ops/reduction/argmax_operation.hpp>
#include <rexlib/ops/reduction/argmin_operation.hpp>
#include <rexlib/ops/reduction/count_nonzero_operation.hpp>
#include <rexlib/ops/reduction/cumulative_sum_operation.hpp>
#include <rexlib/ops/reduction/logsumexp_operation.hpp>
#include <rexlib/ops/reduction/mean_operation.hpp>
#include <rexlib/ops/reduction/product_operation.hpp>
#include <rexlib/ops/reduction/sum_operation.hpp>

#include <cstdint>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

using namespace rexlib;
using rexlib::cuda::differential_run;
using rexlib::cuda::reduction_subject;
using rexlib::cuda::tolerance;
using rexlib::cuda::value_domain;

namespace
{

/// Make the operation of a reduction along some axes.
template <typename Op>
std::shared_ptr<const operation> make_reduction(
	ops::axis_list axes,
	bool keep_dimensions
)
{
	return std::make_shared<Op>(std::move(axes), keep_dimensions);
}

/// Make the operation of a softmax along some axes, which it has no choice
/// to keep.
std::shared_ptr<const operation> make_softmax(
	ops::axis_list axes,
	bool /*keep_dimensions*/
)
{
	return std::make_shared<ops::softmax_operation>(std::move(axes));
}

/// Make the operation of a cumulative sum along one axis, which it has no
/// choice to keep.
std::shared_ptr<const operation> make_cumulative_sum(
	ops::axis_list axes,
	bool /*keep_dimensions*/
)
{
	return std::make_shared<ops::cumulative_sum_operation>(std::move(axes));
}

/// The tolerance of a reduction whose result does not depend on the
/// order: integers, booleans, and the elements a comparison selects.
tolerance make_exact(numerical_type /*type*/, ops::axis_list /*axes*/)
{
	return tolerance();
}

/// The domain of a product across layouts: values whose products along
/// the longest lines swept, of 120 elements, mostly stay finite, even in
/// half precision, so that their rounding is compared and not only their
/// overflow. The logarithm of the modulus of a draw averages about 0.
value_domain make_product_domain(numerical_type type)
{
	switch (get_category(type))
	{
	case numerical_type_category::floating_point:
		return value_domain(-2.5, 2.5);
	case numerical_type_category::complex:
		return value_domain(-1.5, 1.5);
	default:
		return value_domain();
	}
}

/// The domain of the location of an extremum across layouts: four whole
/// numbers, so that most lines hold the extremum more than once and the
/// smallest index has to win the tie wherever the elements are merged.
/// Booleans hold two values anyway.
value_domain make_tied_domain(numerical_type type)
{
	return type == numerical_type::boolean
		? value_domain()
		: value_domain::make_whole_numbers(0, 3);
}

/// The domain of a large product: any integers, which wrap in any order,
/// and signs for real floating point values, whose products of other
/// values soon overflow or underflow. Complex values are left out: their
/// parts drawn as signs have a modulus of √2.
std::optional<value_domain> make_large_product_domain(
	numerical_type type,
	std::uint64_t /*reduced*/
)
{
	switch (get_category(type))
	{
	case numerical_type_category::floating_point:
		return value_domain::make_signs();
	case numerical_type_category::complex:
		return std::nullopt;
	default:
		return value_domain();
	}
}

/// The domain of a large cumulative sum: fractions for floating point and
/// complex values, so that the order of the additions shows in the bits,
/// and any integers, which wrap in any order.
std::optional<value_domain> make_large_scan_domain(
	numerical_type type,
	std::uint64_t /*reduced*/
)
{
	switch (get_category(type))
	{
	case numerical_type_category::floating_point:
	case numerical_type_category::complex:
		return value_domain(-1.0, 1.0);
	default:
		return value_domain();
	}
}

/// The reductions the device computes, softmax, which reduces and then
/// maps, and cumulative_sum, which scans.
std::vector<reduction_subject> make_subjects()
{
	return {
		reduction_subject(
			make_reduction<ops::sum_operation>,
			cuda::make_sum_tolerance,
			16
		),
		reduction_subject(
			make_reduction<ops::product_operation>,
			cuda::make_product_tolerance,
			16
		)
			.with_domain(make_product_domain)
			.with_large_domain(make_large_product_domain),
		reduction_subject(make_reduction<ops::amin_operation>, make_exact, 13)
			.without_empty_axes(),
		reduction_subject(make_reduction<ops::amax_operation>, make_exact, 13)
			.without_empty_axes(),
		reduction_subject(make_reduction<ops::argmin_operation>, make_exact, 13)
			.without_empty_axes()
			.with_domain(make_tied_domain),
		reduction_subject(make_reduction<ops::argmax_operation>, make_exact, 13)
			.without_empty_axes()
			.with_domain(make_tied_domain),
		reduction_subject(make_reduction<ops::any_operation>, make_exact, 16),
		reduction_subject(make_reduction<ops::all_operation>, make_exact, 16),
		reduction_subject(
			make_reduction<ops::count_nonzero_operation>,
			make_exact,
			16
		),
		reduction_subject(
			make_reduction<ops::mean_operation>,
			cuda::make_mean_tolerance,
			14
		),
		reduction_subject(
			make_reduction<ops::logsumexp_operation>,
			cuda::make_logsumexp_tolerance,
			3
		),
		reduction_subject(make_softmax, cuda::make_softmax_tolerance, 3)
			.without_kept_axes(),
		reduction_subject(
			make_cumulative_sum,
			cuda::make_cumulative_sum_tolerance,
			16
		)
			.without_kept_axes()
			.along_one_axis()
			.with_large_domain(make_large_scan_domain),
	};
}

} // anonymous namespace

TEST_CASE(
	"the reductions should agree with the CPU on every type, along every "
	"set of axes, wherever their operands lie",
	"[cuda][reduction]"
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
	const auto subjects = make_subjects();
	cuda::check_reduction_across_layouts(runner, make_span(subjects));
}

TEST_CASE(
	"the reductions should agree with the CPU along axes without elements",
	"[cuda][reduction]"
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
	const auto subjects = make_subjects();
	cuda::check_reduction_over_empty_axes(runner, make_span(subjects));
}

TEST_CASE(
	"the reductions should agree with the CPU on notable values",
	"[cuda][reduction]"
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
	const auto subjects = make_subjects();
	cuda::check_reduction_on_notable_values(runner, make_span(subjects));
}

TEST_CASE(
	"the reductions should agree with the CPU on large arrays",
	"[cuda][reduction]"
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
	const auto subjects = make_subjects();
	const std::vector<numerical_type> types = {
		numerical_type::int8,
		numerical_type::int32,
		numerical_type::float16,
		numerical_type::float32,
		numerical_type::float64,
		numerical_type::complex_float32,
	};
	cuda::check_reduction_on_large_arrays(
		runner,
		make_span(subjects),
		make_span(types)
	);
}
