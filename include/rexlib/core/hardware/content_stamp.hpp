// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <cstdint>

namespace rexlib
{

class content_stamp_source;
class operand_descriptor;

/**
 * @brief Stands for the contents of a piece of memory at one moment.
 *
 * Whoever launches a program says what it knows of the contents of each
 * input by binding a stamp to it in the @ref command. A program that keeps
 * something it made of an input sets the stamp on the descriptor of that
 * input and asks @ref operand_descriptor::has_contents_of whether what it
 * kept still stands. A stamp is opaque: it has no value to read and no
 * comparison of its own, because the same stamp on two layouts of one memory
 * describes two different operands.
 *
 * @par Unknown contents
 * A default constructed stamp stands for no known contents. It is the stamp
 * of every operand whose memory something other than the commands of the
 * library may write, and it never matches another, itself included.
 *
 * @see command::bind_input_stamps
 */
class content_stamp
{
public:
	/**
	 * @brief Construct the stamp of no known contents.
	 */
	content_stamp() noexcept
		: m_value(0)
	{
	}

private:
	friend class content_stamp_source;
	friend class operand_descriptor;

	explicit content_stamp(std::uint64_t value) noexcept
		: m_value(value)
	{
	}

	std::uint64_t m_value;

};

} // namespace rexlib
