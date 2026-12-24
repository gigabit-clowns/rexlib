// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "unit_transfer_reader.hpp"
#include "unit_transfer_table.hpp"

#include <backends/cpu/em/skeletons/central_slice/slice_disc.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_matching_tuning.hpp>
#include <backends/cpu/loops/loop_schedule.hpp>

#include <cstddef>
#include <type_traits>

namespace rexlib
{
namespace cpu
{

/**
 * @brief The transfer of an image that is its projection as it is: 1.
 *
 * It reads no input.
 */
class unit_transfer
{
public:
	/**
	 * @brief Whether the transfer reads an input.
	 */
	using has_input_type = std::false_type;

	/**
	 * @brief Parameters of the operation. There are none.
	 */
	struct parameters_type
	{
	};

	/**
	 * @brief The transfer image of a call.
	 *
	 * @tparam T The real type of the images.
	 */
	template <typename T>
	using table_type = unit_transfer_table<T>;

	/**
	 * @brief The reader of the transfer image of a call for one thread.
	 *
	 * @tparam T The real type of the images.
	 */
	template <typename T>
	using reader_type = unit_transfer_reader<T>;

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
	 * @brief Make the transfer image of a call.
	 *
	 * @tparam T The real type of the images.
	 * @param parameters The parameters of the operation. Not read.
	 * @param disc The samples of an image the call reads.
	 * @param tuning The tuning. Not read.
	 * @param schedule The threads. Not used.
	 * @return table_type<T> The image.
	 */
	template <typename T>
	static table_type<T> make_table(
		const parameters_type &parameters,
		const slice_disc &disc,
		const slice_matching_tuning &tuning,
		const loop_schedule &schedule
	);
};

} // namespace cpu
} // namespace rexlib

#include "unit_transfer.inl"
