// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/hardware/buffer.hpp>
#include <rexlib/core/ndarray/access_hazard_tracker.hpp>
#include <rexlib/core/ndarray/array_descriptor.hpp>

#include "content_stamp_source.hpp"

#include <memory>

namespace rexlib
{

class array_implementation
{
public:
	array_implementation() = default;

	/**
	 * @brief Construct an array over memory that somebody supplies.
	 *
	 * Whoever supplies the memory may write it, so its contents are never
	 * known.
	 */
	array_implementation(
		std::shared_ptr<buffer> storage,
		array_descriptor descriptor
	);

	/**
	 * @brief Construct an array over the memory of another.
	 *
	 * The two share the tracker and the contents of that memory.
	 */
	array_implementation(
		const array_implementation &source,
		array_descriptor descriptor
	);
	array_implementation(const array_implementation &other) = default;
	array_implementation(array_implementation &&other) = default;
	~array_implementation() = default;

	array_implementation&
	operator=(const array_implementation &other) = default;
	array_implementation&
	operator=(array_implementation &&other) = default;

	/**
	 * @brief Make an array over memory that was just allocated for it.
	 *
	 * Only what is dispatched on the array and on those made from it can
	 * write such memory, so its contents are known until it is handed out.
	 *
	 * @param storage The memory. Nothing else may hold the means to write
	 * it.
	 * @param descriptor The descriptor of the array.
	 * @return array_implementation The array.
	 */
	static array_implementation make_allocated(
		std::shared_ptr<buffer> storage,
		array_descriptor descriptor
	);

	const array_descriptor& get_descriptor() const noexcept;

	buffer* get_storage() const noexcept;

	const std::shared_ptr<buffer>& share_storage() const noexcept;

	access_hazard_tracker* get_access_hazard_tracker() const noexcept;

	content_stamp_source* get_content_stamp_source() const noexcept;

private:
	// What the arrays over one memory have in common.
	class memory_record
	{
	public:
		explicit memory_record(bool known_contents);

		access_hazard_tracker& get_tracker() noexcept;
		content_stamp_source& get_contents() noexcept;

	private:
		access_hazard_tracker m_tracker;
		content_stamp_source m_contents;

	};

	std::shared_ptr<buffer> m_storage;
	std::shared_ptr<memory_record> m_record;
	array_descriptor m_descriptor;

	array_implementation(
		std::shared_ptr<buffer> storage,
		array_descriptor descriptor,
		bool known_contents
	);

};

} // namespace rexlib

#include "array_implementation.inl"
