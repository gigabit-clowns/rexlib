// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "ctf_transfer_evaluator.hpp"

#include <backends/cpu/loops/loop_schedule.hpp>

#include <rexlib/core/layout/joint_layout.hpp>

#include <cstddef>
#include <vector>

namespace rexlib
{
namespace cpu
{

/**
 * @brief The CTF images of the elements of the CTF parameters of a call.
 *
 * The table holds the image of every element when all of them fit a byte
 * budget, and no image otherwise.
 *
 * @tparam T The real type of the images.
 *
 * @see ctf_transfer_reader
 */
template <typename T>
class ctf_transfer_table
{
public:
	/**
	 * @brief Construct the table of a call.
	 *
	 * @param evaluator The evaluator of the images.
	 * @param elements The layout of the elements of the CTF parameters:
	 * their only operand, at its offset.
	 * @param ctf The CTF parameters.
	 * @param byte_budget The bytes the images may take.
	 * @param schedule The threads to spread the elements over.
	 */
	ctf_transfer_table(
		const ctf_transfer_evaluator<T> &evaluator,
		const joint_layout &elements,
		const T *ctf,
		std::size_t byte_budget,
		const loop_schedule &schedule
	);

	/**
	 * @brief Get the evaluator of the images.
	 *
	 * @return const ctf_transfer_evaluator<T>& The evaluator.
	 */
	const ctf_transfer_evaluator<T>& get_evaluator() const noexcept;

	/**
	 * @brief Check whether the table holds the images.
	 *
	 * @return bool True when it holds the image of every element.
	 */
	bool holds_images() const noexcept;

	/**
	 * @brief Get the image of an element.
	 *
	 * The table must hold the images.
	 *
	 * @param index The position of the element in the traversal of the
	 * layout of the elements.
	 * @return const T* The image.
	 */
	const T* get_image(std::size_t index) const noexcept;

private:
	ctf_transfer_evaluator<T> m_evaluator;
	bool m_holds_images;
	std::vector<T> m_images;
};

} // namespace cpu
} // namespace rexlib

#include "ctf_transfer_table.inl"
