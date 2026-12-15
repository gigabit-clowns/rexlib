// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "sample_program.hpp"

#include <rexlib/core/dispatch/operand_descriptor.hpp>

#include <cstddef>
#include <memory>

namespace sample
{

class sample_packed_input;

/**
 * @brief Copies a one dimensional operand of int32 into another.
 *
 * The elements of the source are packed first, and the packed elements are
 * kept: while the source holds the same contents, the next copy of it packs
 * nothing.
 */
class sample_copy_program final
	: public sample_program
{
public:
	/**
	 * @brief Construct the program.
	 *
	 * @param packed Where the packed elements of the source are kept.
	 * @param source The descriptor of the source. What it holds is known at
	 * each launch, from the command.
	 * @param count Number of elements to write.
	 * @param offset Position of the first element in the destination
	 * buffer, in elements.
	 * @param stride Distance between one element and the next in the
	 * destination buffer, in elements.
	 */
	sample_copy_program(
		std::shared_ptr<sample_packed_input> packed,
		rexlib::operand_descriptor source,
		std::size_t count,
		std::ptrdiff_t offset,
		std::ptrdiff_t stride
	) noexcept;

	void execute(
		rexlib::span<const std::shared_ptr<rexlib::buffer>> outputs,
		rexlib::span<const std::shared_ptr<const rexlib::buffer>> inputs,
		rexlib::span<const rexlib::content_stamp> input_stamps,
		rexlib::span<const std::shared_ptr<rexlib::buffer>> scratch
	) const override;

private:
	std::shared_ptr<sample_packed_input> m_packed;
	rexlib::operand_descriptor m_source;
	std::size_t m_count;
	std::ptrdiff_t m_offset;
	std::ptrdiff_t m_stride;
};

} // namespace sample
