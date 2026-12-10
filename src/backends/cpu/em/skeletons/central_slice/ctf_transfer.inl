// SPDX-License-Identifier: GPL-3.0-only

#include "ctf_transfer.hpp"

#include <backends/cpu/em/parameters/ctf_optics/make_ctf_phase_coefficients.hpp>

namespace rexlib
{
namespace cpu
{

template <typename Op>
inline
ctf_transfer::parameters_type ctf_transfer::make_parameters(
	const Op &operation,
	std::size_t extent
) noexcept
{
	return make_ctf_phase_coefficients(
		operation.get_optics(),
		operation.get_pixel_size(),
		extent
	);
}

template <typename T>
inline
ctf_transfer::table_type<T> ctf_transfer::make_table(
	const parameters_type &parameters,
	const operand_core &core,
	const joint_layout &layout,
	const T *ctf,
	const slice_disc &disc,
	const slice_matching_tuning &tuning,
	const loop_schedule &schedule
)
{
	return table_type<T>(
		ctf_transfer_evaluator<T>(parameters, core, disc),
		layout,
		ctf,
		tuning.get_transfer_byte_budget(),
		schedule
	);
}

} // namespace cpu
} // namespace rexlib
