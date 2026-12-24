// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "ctf_transfer_reader.hpp"
#include "ctf_transfer_table.hpp"

#include <backends/cpu/em/skeletons/central_slice/slice_disc.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_matching_tuning.hpp>
#include <backends/cpu/loops/loop_schedule.hpp>

#include <core/layout/operand_core.hpp>

#include <rexlib/backends/portable/em/parameters/ctf_optics/ctf_phase_coefficients.hpp> // editorconfig-checker-disable-line
#include <rexlib/core/layout/joint_layout.hpp>

#include <cstddef>
#include <type_traits>

namespace rexlib
{
namespace cpu
{

/**
 * @brief The transfer of an image seen through its contrast transfer
 * function: the CTF c(k).
 *
 * It reads one input, the CTF parameters of each image.
 */
class ctf_transfer
{
public:
	/**
	 * @brief Whether the transfer reads an input.
	 */
	using has_input_type = std::true_type;

	/**
	 * @brief Parameters of the operation: the coefficients of the phase.
	 */
	using parameters_type = portable::ctf_phase_coefficients;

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
	 * @brief Get the parameters of an operation.
	 *
	 * @tparam Op The operation, with the optics and the pixel size.
	 * @param operation The operation.
	 * @param extent The extent of a slice.
	 * @return parameters_type The parameters.
	 */
	template <typename Op>
	static parameters_type make_parameters(
		const Op &operation,
		std::size_t extent
	) noexcept;

	/**
	 * @brief Make the transfer images of a call.
	 *
	 * @tparam T The real type of the images.
	 * @param parameters The parameters of the operation.
	 * @param core The core of the CTF parameters.
	 * @param layout The layout of the elements of the CTF parameters.
	 * @param ctf The CTF parameters.
	 * @param disc The samples of an image the call reads.
	 * @param tuning The tuning, with the bytes the images may take.
	 * @param schedule The threads to spread the images over.
	 * @return table_type<T> The images.
	 */
	template <typename T>
	static table_type<T> make_table(
		const parameters_type &parameters,
		const operand_core &core,
		const joint_layout &layout,
		const T *ctf,
		const slice_disc &disc,
		const slice_matching_tuning &tuning,
		const loop_schedule &schedule
	);
};

} // namespace cpu
} // namespace rexlib

#include "ctf_transfer.inl"
