// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/dispatch/operand_descriptor.hpp>

#include <cstddef>
#include <cstdint>
#include <mutex>
#include <vector>

namespace sample
{

/**
 * @brief The elements of a one dimensional input of int32, one after the
 * other.
 *
 * It is what the sample backend makes of an input before it uses it, kept
 * for as long as the input holds the same contents: the next program that
 * reads the same input finds its elements packed. A backend with memory of
 * its own keeps there what this keeps in a vector.
 *
 * The programs of a dispatcher share one of these, and nothing in rexlib
 * orders them on it, so every read is made under a lock.
 */
class sample_packed_input
{
public:
	sample_packed_input() = default;
	sample_packed_input(const sample_packed_input &other) = delete;
	sample_packed_input(sample_packed_input &&other) = delete;
	~sample_packed_input() = default;

	sample_packed_input& operator=(const sample_packed_input &other) = delete;
	sample_packed_input& operator=(sample_packed_input &&other) = delete;

	/**
	 * @brief Read the packed elements of an input.
	 *
	 * The elements are packed first, unless the ones held are those of an
	 * input with the same contents.
	 *
	 * @tparam Reader Callable with a `const std::vector<std::int32_t>&`.
	 * @param source The descriptor of the input, with the stamp its command
	 * gives it.
	 * @param data The storage of the input.
	 * @param reader Called once with the packed elements. They are not to
	 * be used after it returns.
	 */
	template <typename Reader>
	void read(
		const rexlib::operand_descriptor &source,
		const std::int32_t *data,
		const Reader &reader
	);

	/**
	 * @brief Get how many times an input was packed in this process.
	 *
	 * @return std::size_t The count, for the tests of the plugin.
	 */
	static std::size_t get_packing_count() noexcept;

private:
	std::mutex m_mutex;
	rexlib::operand_descriptor m_source;
	std::vector<std::int32_t> m_elements;

	void pack(
		const rexlib::operand_descriptor &source,
		const std::int32_t *data
	);
};

} // namespace sample

#include "sample_packed_input.inl"
