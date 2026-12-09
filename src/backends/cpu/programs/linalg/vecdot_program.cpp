// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/linalg/vecdot_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/skeletons/reduction/reduction_program_builder.hpp>
#include <backends/cpu/skeletons/default_kernel_factory.hpp>
#include <backends/cpu/loops/reduction_element_adaptor.hpp>
#include <backends/cpu/numerical/load_store.hpp>

#include <rexlib/backends/portable/numerical/arithmetic.hpp>
#include <rexlib/core/meta/type_list.hpp>

#include <complex>
#include <cstddef>

namespace rexlib
{
namespace cpu
{

namespace
{

/**
 * @brief Sum the products of two operands along the contracted axis.
 *
 * The first operand is conjugated, as the array API's vecdot does, so a
 * vector contracted with itself gives its squared magnitude.
 *
 * The only reduction taking two inputs, which is why it spells its members
 * out rather than using the fold adaptor: what enters the accumulator is
 * built from a pair of elements, not from one.
 */
struct vecdot_kernel
{
	template <typename Outputs, typename Inputs>
	struct accumulators
	{
		using type = type_list<
			typename element_compute_type<
				typename type_list_element<0, Outputs>::type
			>::type
		>;
	};

	template <typename Accumulator, typename T>
	void seed(
		Accumulator &accumulator,
		const T *left,
		const T *right
	) const noexcept
	{
		accumulator =
			portable::conjugated_product_of(load(left), load(right));
	}

	template <typename Accumulator, typename T>
	void combine(
		Accumulator &accumulator,
		const T *left,
		const T *right
	) const noexcept
	{
		accumulator +=
			portable::conjugated_product_of(load(left), load(right));
	}

	template <typename Accumulator>
	void merge(
		Accumulator &accumulator,
		const Accumulator &other
	) const noexcept
	{
		accumulator += other;
	}

	template <typename U, typename Accumulator>
	void finalize(
		U *result,
		const Accumulator &accumulator,
		std::size_t /*count*/
	) const noexcept
	{
		store(result, accumulator);
	}

	// A contraction over no elements is an empty sum.
	template <typename Accumulator>
	void identity(Accumulator &accumulator) const noexcept
	{
		accumulator = Accumulator(0);
	}
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	vecdot,
	reduction_program_builder<
		ops::vecdot_operation,
		default_kernel_factory<reduction_element_adaptor<vecdot_kernel>>
	>
);

} // namespace cpu
} // namespace rexlib
