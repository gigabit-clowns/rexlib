// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/linalg/cross_operation.hpp>

#include <backends/cpu/skeletons/batched_core/batched_core_program_builder.hpp>
#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/hardware/functor_program.hpp>
#include <backends/cpu/numerical/load_store.hpp>
#include <backends/cpu/skeletons/batched_core/batched_core_layout_plan.hpp>

#include <rexlib/backends/cpu/dispatch/cpu_program_builder.hpp>
#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/dispatch/rule_program_builder.hpp>
#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/operation/shape_rule/shape_rule_accessors.hpp>

#include <cstddef>
#include <memory>
#include <utility>

namespace rexlib
{
namespace cpu
{

namespace
{

/**
 * @brief Cross product of two three-component vectors, once per batch
 * element.
 *
 * The named axis always has extent three regardless of shape, so unlike
 * matmul/matvec/vecmat there is no size grid to dispatch: every instance
 * computes the three components directly. Every component is read before
 * any is written, and each is computed in the type load() widens it to.
 */
template <typename T>
class cross_core_kernel
{
public:
	cross_core_kernel(
		const operand_core &out_core,
		const operand_core &left_core,
		const operand_core &right_core
	)
		: m_out_stride(out_core.get_stride(0))
		, m_left_stride(left_core.get_stride(0))
		, m_right_stride(right_core.get_stride(0))
	{
	}

	void operator()(T *out, const T *left, const T *right) const noexcept
	{
		const auto l0 = load(left);
		const auto l1 = load(left + m_left_stride);
		const auto l2 = load(left + 2 * m_left_stride);
		const auto r0 = load(right);
		const auto r1 = load(right + m_right_stride);
		const auto r2 = load(right + 2 * m_right_stride);
		store(out, l1 * r2 - l2 * r1);
		store(out + m_out_stride, l2 * r0 - l0 * r2);
		store(out + 2 * m_out_stride, l0 * r1 - l1 * r0);
	}

private:
	std::ptrdiff_t m_out_stride;
	std::ptrdiff_t m_left_stride;
	std::ptrdiff_t m_right_stride;
};

/**
 * @brief CPU program builder for cross.
 *
 * Not built from batched_core_program_builder: cross's core axis is a caller
 * chosen parameter rather than always the trailing one, so it plans with
 * batched_core_layout_plan::for_named_axis.
 */
class cross_program_builder final
	: public rule_program_builder<
		cross_program_builder,
		cpu_program_builder,
		ops::cross_operation
	>
{
public:
	batched_core_layout_plan make_plan(
		const ops::cross_operation &operation,
		span<const operand_descriptor> output_descriptors,
		span<const operand_descriptor> input_descriptors
	) const
	{
		using accessors_type =
			shape_rule_accessors<ops::cross_operation::shape_rule_type>;
		const auto axes =
			accessors_type::get_named_axes(operation.get_parameters());

		return batched_core_layout_plan::for_named_axis(
			output_descriptors,
			input_descriptors,
			axes[0]
		);
	}

	template <typename Out, typename... Ins>
	std::shared_ptr<program> make_program(
		const ops::cross_operation& /*operation*/,
		batched_core_layout_plan &plan,
		type_list<Out> output_element_types,
		type_list<Ins...> input_element_types,
		command_queue& /*queue*/,
		program_cache* /*cache*/
	) const
	{
		cross_core_kernel<Out> kernel(
			plan.get_output_core(),
			plan.get_left_core(),
			plan.get_right_core()
		);
		using loop_functor_type = batched_core_loop_functor<
			cross_core_kernel<Out>,
			type_list<Out>,
			type_list<Ins...>
		>;
		return make_functor_program(
			loop_functor_type(std::move(kernel), std::move(plan)),
			output_element_types,
			input_element_types
		);
	}
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(cross, cross_program_builder);

} // namespace cpu
} // namespace rexlib
