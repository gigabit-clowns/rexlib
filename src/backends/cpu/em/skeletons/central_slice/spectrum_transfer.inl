// SPDX-License-Identifier: GPL-3.0-only

#include "spectrum_transfer.hpp"

namespace rexlib
{
namespace cpu
{

template <typename Op>
inline
spectrum_transfer::parameters_type spectrum_transfer::make_parameters(
	const Op& /*operation*/,
	std::size_t /*extent*/
) noexcept
{
	return parameters_type();
}

template <typename T>
inline
spectrum_transfer::table_type<T> spectrum_transfer::make_table(
	const parameters_type& /*parameters*/,
	const operand_core &core,
	const joint_layout& /*layout*/,
	const T* /*weights*/,
	const slice_disc &disc,
	const slice_matching_tuning& /*tuning*/,
	const loop_schedule& /*schedule*/
)
{
	return table_type<T>(core, disc);
}

} // namespace cpu
} // namespace rexlib
