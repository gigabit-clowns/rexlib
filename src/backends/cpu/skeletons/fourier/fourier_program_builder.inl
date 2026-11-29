// SPDX-License-Identifier: GPL-3.0-only

#include "fourier_program_builder.hpp"

#include <rexlib/core/operation/shape_rule/shape_rule_accessors.hpp>
#include <backends/cpu/hardware/functor_program.hpp>

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/platform/cpp_attributes.hpp>

#include <backends/cpu/loops/loop_schedule.hpp>
#include <backends/cpu/loops/parallel_grain.hpp>

#include <tuple>
#include <utility>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Adapts a Fourier transform to the functor_program interface.
 *
 * Stores the transform and the planned iteration, and on invocation displaces
 * each operand pointer by its offset and hands the two over. The offsets are
 * applied here, once and in one place, so that everything downstream describes
 * an array starting where it is pointed at.
 */
template <typename Transform, typename Outputs, typename Inputs>
class fourier_transform_functor;

template <typename Transform, typename Out, typename In>
class fourier_transform_functor<Transform, type_list<Out>, type_list<In>>
{
public:
	fourier_transform_functor(Transform transform, fourier_layout_plan plan)
		: m_transform(std::move(transform))
		, m_plan(std::move(plan))
	{
	}

	void operator()(
		std::tuple<Out*> outputs,
		std::tuple<const In*> inputs,
		std::tuple<>,
		thread_pool &pool
	) const
	{
		// The grain is stated per element, for the conversion pass.
		m_transform(
			m_plan,
			std::get<0>(outputs) + m_plan.get_output_offset(),
			std::get<0>(inputs) + m_plan.get_input_offset(),
			loop_schedule(pool, grain_for_cost(1))
		);
	}

private:
	REXLIB_NO_UNIQUE_ADDRESS Transform m_transform;
	fourier_layout_plan m_plan;
};

template <typename Op, typename Transform, template <typename...> class Support>
fourier_layout_plan
fourier_program_builder<Op, Transform, Support>::make_plan(
	const Op &operation,
	span<const operand_descriptor> output_descriptors,
	span<const operand_descriptor> input_descriptors
) const
{
	using accessors_type =
		shape_rule_accessors<typename Op::shape_rule_type>;

	return fourier_layout_plan(
		output_descriptors[0],
		input_descriptors[0],
		accessors_type::get_named_axes(operation.get_parameters()),
		Transform::get_kind()
	);
}

template <typename Op, typename Transform, template <typename...> class Support>
template <typename... Outs, typename... Ins>
auto
fourier_program_builder<Op, Transform, Support>::make_loop_functor(
	const Op &operation,
	fourier_layout_plan &plan,
	type_list<Outs...> /*output_element_types*/,
	type_list<Ins...> /*input_element_types*/
) const
{
	// The convention is a parameter of the operation and the direction is
	// baked into the transform's own type, so between the two the scale is
	// settled before a single element is read.
	Transform transform(operation.get_normalization());

	return fourier_transform_functor<
		Transform,
		type_list<Outs...>,
		type_list<Ins...>
	>(std::move(transform), std::move(plan));
}

template <
	typename Op,
	typename Transform,
	template <typename...> class Support
>
template <typename... Outs, typename... Ins>
std::shared_ptr<program>
fourier_program_builder<Op, Transform, Support>::make_program(
	const Op &operation,
	fourier_layout_plan &plan,
	type_list<Outs...> output_element_types,
	type_list<Ins...> input_element_types,
	command_queue& /*queue*/,
	program_cache* /*cache*/
) const
{
	return make_functor_program(
		make_loop_functor(
			operation,
			plan,
			output_element_types,
			input_element_types
		),
		output_element_types,
		input_element_types
	);
}

} // namespace cpu
} // namespace rexlib
