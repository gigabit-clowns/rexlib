// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/linalg/matmul_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/skeletons/batched_core/batched_core_program_builder.hpp>
#include <backends/cpu/skeletons/batched_core/batched_core_layout_plan.hpp>
#include <backends/cpu/loops/loop_schedule.hpp>
#include <backends/cpu/libraries/eigen/gemm/eigen_gemm.hpp>
#include <rexlib/core/operation/type_rule/rule_type_dispatch.hpp>

#include <rexlib/core/meta/type_list.hpp>

#include <algorithm>
#include <cstddef>

namespace rexlib
{
namespace cpu
{

namespace
{

/**
 * @brief Multiply a (m, k) matrix by a (k, n) matrix, once per batch
 * element.
 *
 * Resolves, once at construction, which Eigen mapping to use: a fully
 * unrolled fixed-size GEMM when every operand is contiguous of a shared
 * major order and every extent is at most four, or a fully dynamic one
 * otherwise. See eigen_gemm.hpp.
 */
template <typename T>
class matmul_core_kernel
{
public:
	matmul_core_kernel(
		const operand_core &out_core,
		const operand_core &left_core,
		const operand_core &right_core
	)
		: m_out_core(out_core)
		, m_left_core(left_core)
		, m_right_core(right_core)
		, m_gemm(resolve_gemm<T>(
			left_core.get_extent(0), left_core.get_extent(1),
			right_core.get_extent(1),
			classify_core_layout(out_core),
			classify_core_layout(left_core),
			classify_core_layout(right_core)
		))
		, m_cost(
			std::max<std::size_t>(
				left_core.get_extent(0) * left_core.get_extent(1) *
				right_core.get_extent(1),
				1
			)
		)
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
		m_gemm(out, left, right, m_out_core, m_left_core, m_right_core);
	}

	// The multiplications of one product.
	std::size_t get_element_cost() const noexcept
	{
		return m_cost;
	}

	std::size_t get_inner_count() const noexcept
	{
		return 0;
	}

private:
	operand_core m_out_core;
	operand_core m_left_core;
	operand_core m_right_core;
	gemm_fn<T> m_gemm;
	std::size_t m_cost;
};

struct matmul_kernel_factory
{
	template <typename Op, typename Out, typename In0, typename In1>
	auto operator()(
		const Op &/*operation*/,
		type_list<Out>,
		type_list<In0, In1>,
		const batched_core_layout_plan &plan
	) const
	{
		return matmul_core_kernel<Out>(
			plan.get_output_core(0),
			plan.get_input_core(0),
			plan.get_input_core(1)
		);
	}
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	matmul,
	batched_core_program_builder<
		ops::matmul_operation,
		matmul_kernel_factory,
		eigen_scalar_support
	>
);

} // namespace cpu
} // namespace rexlib
