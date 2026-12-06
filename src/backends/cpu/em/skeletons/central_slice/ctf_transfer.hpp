// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "ctf_transfer_reader.hpp"
#include "ctf_transfer_table.hpp"

#include <backends/cpu/em/parameters/ctf_optics/ctf_phase_coefficients.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_disc.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_matching_layout_plan.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/em/skeletons/central_slice/slice_matching_tuning.hpp>
#include <backends/cpu/loops/loop_schedule.hpp>

#include <rexlib/core/platform/constexpr.hpp>
#include <rexlib/em/ops/alignment/match_ctf_slices_operation.hpp>

#include <cstddef>

namespace rexlib
{
namespace cpu
{

/**
 * @brief The transfer of match_ctf_slices: the CTF c(k) of an image.
 *
 * @see em::match_ctf_slices_operation
 */
class ctf_transfer
{
public:
	/**
	 * @brief Parameters of the operation: the coefficients of the phase.
	 */
	using parameters_type = ctf_phase_coefficients;

	/**
	 * @brief The transfer images of a call.
	 *
	 * @tparam T The real type of the images.
	 */
	template <typename T>
	using table_type = ctf_transfer_table<T>;

	/**
	 * @brief The reader of the transfer images of a call for one thread.
	 *
	 * @tparam T The real type of the images.
	 */
	template <typename T>
	using reader_type = ctf_transfer_reader<T>;

	/**
	 * @brief Index of the CTF parameters among the inputs.
	 */
	static REXLIB_CONST_CONSTEXPR std::size_t parameter_index = 5;

	/**
	 * @brief Index of the radial weights among the inputs.
	 */
	static REXLIB_CONST_CONSTEXPR std::size_t radial_index = 6;

	/**
	 * @brief Get the parameters of an operation.
	 *
	 * @param operation The operation.
	 * @param extent The extent of a slice.
	 * @return parameters_type The parameters.
	 */
	static parameters_type make_parameters(
		const em::match_ctf_slices_operation &operation,
		std::size_t extent
	) noexcept;

	/**
	 * @brief Make the transfer images of a call.
	 *
	 * @tparam T The real type of the images.
	 * @param parameters The parameters of the operation.
	 * @param plan The plan of the operands.
	 * @param ctf The CTF parameters.
	 * @param disc The samples of an image the call reads.
	 * @param tuning The tuning, with the bytes the images may take.
	 * @param schedule The threads to spread the images over.
	 * @return table_type<T> The images.
	 */
	template <typename T>
	static table_type<T> make_table(
		const parameters_type &parameters,
		const slice_matching_layout_plan &plan,
		const T *ctf,
		const slice_disc &disc,
		const slice_matching_tuning &tuning,
		const loop_schedule &schedule
	);
};

} // namespace cpu
} // namespace rexlib

#include "ctf_transfer.inl"
