// SPDX-License-Identifier: GPL-3.0-only

#include "unit_transfer.hpp"

namespace rexlib
{
namespace cpu
{

template <typename Op>
inline
unit_transfer::parameters_type unit_transfer::make_parameters(
	const Op& /*operation*/,
	std::size_t /*extent*/
) noexcept
{
	return parameters_type();
}

template <typename T>
inline
unit_transfer::table_type<T> unit_transfer::make_table(
	const parameters_type& /*parameters*/,
	const slice_disc &disc,
	const slice_matching_tuning& /*tuning*/,
	const loop_schedule& /*schedule*/
)
{
	return table_type<T>(disc.get_extent());
}

} // namespace cpu
} // namespace rexlib
