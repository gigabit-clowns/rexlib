// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "spectrum_transfer_reader.hpp"
#include "spectrum_transfer_table.hpp"

#include <backends/cpu/em/skeletons/central_slice/slice_disc.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_matching_tuning.hpp>
#include <backends/cpu/loops/loop_schedule.hpp>

#include <core/layout/operand_core.hpp>

#include <rexlib/core/layout/joint_layout.hpp>

#include <cstddef>
#include <type_traits>

namespace rexlib
{
namespace cpu
{

/**
 * @brief The transfer of an image given as a value per frequency.
 *
 * It reads one input, a real half spectrum of each image.
 */
class spectrum_transfer
{
public:
	/**
	 * @brief Whether the transfer reads an input.
	 */
	using has_input_type = std::true_type;

	/**
	 * @brief Parameters of the operation. There are none.
	 */
	struct parameters_type
	{
	};

	/**
	 * @brief How the transfer images of a call are stored.
	 *
	 * @tparam T The real type of the images.
	 */
	template <typename T>
	using table_type = spectrum_transfer_table;

	/**
	 * @brief The reader of the transfer images of a call for one thread.
	 *
	 * @tparam T The real type of the images.
	 */
	template <typename T>
	using reader_type = spectrum_transfer_reader<T>;

	/**
	 * @brief Get the parameters of an operation.
	 *
	 * @tparam Op The operation.
	 * @param operation The operation. Not read.
	 * @param extent The extent of a slice. Not read.
	 * @return parameters_type No parameters.
	 */
	template <typename Op>
	static parameters_type make_parameters(
		const Op &operation,
		std::size_t extent
	) noexcept;

	/**
	 * @brief Describe the transfer images of a call.
	 *
	 * @tparam T The real type of the images.
	 * @param parameters The parameters of the operation. Not read.
	 * @param core The core of the images, of extents (n, n / 2 + 1).
	 * @param layout The layout of the elements of the images. Not read.
	 * @param weights The images. Not read.
	 * @param disc The samples of an image the call reads.
	 * @param tuning The tuning. Not read.
	 * @param schedule The threads. Not used.
	 * @return table_type<T> The description.
	 */
	template <typename T>
	static table_type<T> make_table(
		const parameters_type &parameters,
		const operand_core &core,
		const joint_layout &layout,
		const T *weights,
		const slice_disc &disc,
		const slice_matching_tuning &tuning,
		const loop_schedule &schedule
	);
};

} // namespace cpu
} // namespace rexlib

#include "spectrum_transfer.inl"
