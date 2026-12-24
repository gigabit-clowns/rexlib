// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/power/softmax_operation.hpp>

#include "softmax_map_kernel.hpp"
#include "softmax_reduction_kernel.hpp"

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/numerical/load_store.hpp>
#include <backends/cpu/skeletons/reduce_map/reduce_map_program_builder.hpp>
#include <backends/cpu/skeletons/reduction/exponential_sum_kernel_factory.hpp>

#include <rexlib/backends/portable/programs/power/softmax_statistics.hpp>
#include <rexlib/core/meta/type_list.hpp>

namespace rexlib
{
namespace cpu
{

namespace
{

/// The statistics of a softmax of an input, in its computation type.
template <typename In>
struct softmax_statistics_of
{
	using type = portable::softmax_statistics<
		typename element_compute_type<In>::type
	>;
};

/// Makes the map of a softmax of an input, in its computation type.
struct softmax_map_kernel_factory
{
	template <typename Out, typename In, typename Statistics>
	softmax_map_kernel<typename element_compute_type<In>::type> operator()(
		const ops::softmax_operation& /*operation*/,
		type_list<Out> /*output_types*/,
		type_list<In, Statistics> /*input_types*/
	) const
	{
		return {};
	}
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	softmax,
	reduce_map_program_builder<
		ops::softmax_operation,
		softmax_statistics_of,
		exponential_sum_kernel_factory<softmax_reduction_kernel>,
		softmax_map_kernel_factory
	>
);

} // namespace cpu
} // namespace rexlib
