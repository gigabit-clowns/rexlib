// SPDX-License-Identifier: GPL-3.0-only

#include "ctf_transfer.hpp"

namespace rexlib
{
namespace cpu
{

inline
ctf_transfer::parameters_type ctf_transfer::make_parameters(
	const em::match_ctf_slices_operation &operation,
	std::size_t extent
) noexcept
{
	return parameters_type(
		operation.get_optics(),
		operation.get_pixel_size(),
		extent
	);
}

template <typename T>
inline
ctf_transfer::table_type<T> ctf_transfer::make_table(
	const parameters_type &parameters,
	const slice_matching_layout_plan &plan,
	const T *ctf,
	const slice_disc &disc,
	const slice_matching_tuning &tuning,
	const loop_schedule &schedule
)
{
	return table_type<T>(
		ctf_transfer_evaluator<T>(
			parameters,
			plan.get_input_core(parameter_index),
			disc
		),
		plan.get_input_layout(parameter_index),
		ctf,
		tuning.get_transfer_byte_budget(),
		schedule
	);
}

} // namespace cpu
} // namespace rexlib
