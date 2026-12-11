// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/skeletons/batched_core/core_reduce_map_kernel_factory.hpp> // editorconfig-checker-disable-line

#include <backends/cpu/loops/elementwise_element_adaptor.hpp>
#include <backends/cpu/loops/indices/element_index_tags.hpp>
#include <backends/cpu/loops/loop_schedule.hpp>
#include <backends/cpu/loops/reduction_element_adaptor.hpp>
#include <backends/cpu/skeletons/batched_core/batched_core_layout_plan.hpp>
#include <backends/cpu/skeletons/reduction/reducer_reduction_kernel.hpp>

#include <rexlib/backends/portable/programs/reduction/sum_reducer.hpp>
#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/layout/core_frame.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/meta/index_array.hpp>
#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/operation/shape_rule/core_input_indices.hpp>
#include <rexlib/core/operation/shape_rule/shape_rule_descriptor_of.hpp>
#include <rexlib/core/platform/constexpr.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/ops/fourier/fftshift_operation.hpp>

#include "../../hardware/mock/serial_pool.hpp"

#include <array>
#include <cstddef>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;

namespace
{

using shape_rule_type = ops::fftshift_operation::shape_rule_type;

// Writes every element less a value.
class difference_kernel
{
public:
	explicit difference_kernel(double value) noexcept
		: m_value(value)
	{
	}

	void operator()(double *result, const double *value) const noexcept
	{
		*result = *value - m_value;
	}

private:
	double m_value;
};

// Subtracts from every element of a core the sum of all of them.
class sum_subtraction
{
public:
	using statistics_type = std::array<double, 1>;

	static REXLIB_CONST_CONSTEXPR std::size_t pass_count = 1;

	using reduction_type = reduction_element_adaptor<
		reducer_reduction_kernel<portable::sum_reducer>
	>;

	reduction_type make_reduction(
		std::size_t,
		const std::array<double, 1>&
	) const
	{
		return reduction_type();
	}

	template <typename Inputs>
	elementwise_element_adaptor<difference_kernel> make_map(
		const std::array<double, 1> &statistics,
		const Inputs&
	) const
	{
		return make_elementwise_element_adaptor(
			difference_kernel(statistics[0])
		);
	}
};

struct sum_subtraction_factory
{
	template <typename... Outs, typename... Ins>
	sum_subtraction operator()(
		const ops::fftshift_operation&,
		type_list<Outs...>,
		type_list<Ins...>,
		const batched_core_layout_plan&
	) const
	{
		return sum_subtraction();
	}
};

} // anonymous namespace

TEST_CASE(
	"core_reduce_map_kernel_factory should make a kernel reducing the core "
	"of the plan and mapping it with what the reduction gives",
	"[core_reduce_map_kernel_factory]"
)
{
	// Two rows of three elements.
	const std::vector<std::size_t> frame = { 2, 3 };
	const std::array<std::size_t, 1> axes = {{ 1 }};
	const auto core_inputs =
		make_index_array(core_input_indices<shape_rule_type>::type());
	const std::array<operand_descriptor, 1> operands = {{
		operand_descriptor(
			strided_layout::make_contiguous_layout(make_span(frame)),
			numerical_type::float64,
			nullptr
		)
	}};
	const batched_core_layout_plan plan(
		core_frame(frame, make_span(axes)),
		make_span(operands),
		make_span(operands),
		shape_rule_descriptor_of<shape_rule_type>::get().get_input_cores(),
		shape_rule_descriptor_of<shape_rule_type>::get().get_placement(),
		make_span(core_inputs.data(), core_inputs.size()),
		no_index_tag()
	);
	const core_reduce_map_kernel_factory<sum_subtraction_factory> factory{};

	const auto kernel = factory(
		ops::fftshift_operation(ops::axis_list{ 1 }),
		type_list<double>(),
		type_list<double>(),
		plan
	);

	// One reduction and one map over the three elements of the core.
	CHECK( kernel.get_element_cost() == 6 );
	CHECK( kernel.get_inner_count() == 3 );

	std::vector<double> result(6, -1.0);
	const std::vector<double> values = { 1, 2, 3, 4, 5, 6 };
	kernel(
		plan,
		loop_schedule(*get_serial_pool(), 1),
		result.data() + 3,
		values.data() + 3
	);

	CHECK( result == std::vector<double>{ -1, -1, -1, -11, -10, -9 } );
}
