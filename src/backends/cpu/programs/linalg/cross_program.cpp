// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/linalg/cross_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/loops/loop_schedule.hpp>
#include <backends/cpu/numerical/load_store.hpp>
#include <backends/cpu/skeletons/batched_core/batched_core_operand_cores.hpp>
#include <backends/cpu/skeletons/batched_core/batched_core_program_builder.hpp>

#include <rexlib/backends/portable/programs/linalg/cross_functor.hpp>
#include <rexlib/core/dispatch/batched_core_layout_plan.hpp>
#include <rexlib/core/meta/type_list.hpp>

#include <array>
#include <cstddef>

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
 * computes the three components directly, as portable::cross_functor does,
 * in the type load() widens them to. Every component is read before any is
 * written, so the result may be written over an input it carries.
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

	void operator()(
		const batched_core_layout_plan& /*plan*/,
		const loop_schedule& /*inner*/,
		T *out,
		const T *left,
		const T *right
	) const noexcept
	{
		using compute_type = typename element_compute_type<T>::type;
		const std::array<compute_type, 3> l = {{
			load(left),
			load(left + m_left_stride),
			load(left + 2 * m_left_stride),
		}};
		const std::array<compute_type, 3> r = {{
			load(right),
			load(right + m_right_stride),
			load(right + 2 * m_right_stride),
		}};
		const auto product = portable::cross_functor()(l, r);
		store(out, product[0]);
		store(out + m_out_stride, product[1]);
		store(out + 2 * m_out_stride, product[2]);
	}

	// One multiplication per component and operand.
	std::size_t get_element_cost() const noexcept
	{
		return 3;
	}

	std::size_t get_inner_count() const noexcept
	{
		return 0;
	}

private:
	std::ptrdiff_t m_out_stride;
	std::ptrdiff_t m_left_stride;
	std::ptrdiff_t m_right_stride;
};

struct cross_kernel_factory
{
	template <typename Op, typename Out, typename In0, typename In1>
	cross_core_kernel<Out> operator()(
		const Op& /*operation*/,
		type_list<Out>,
		type_list<In0, In1>,
		const batched_core_layout_plan &plan
	) const
	{
		return cross_core_kernel<Out>(
			get_output_core(plan, 0),
			get_input_core(plan, 0),
			get_input_core(plan, 1)
		);
	}
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	cross,
	batched_core_program_builder<ops::cross_operation, cross_kernel_factory>
);

} // namespace cpu
} // namespace rexlib
