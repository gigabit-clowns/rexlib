// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/ndarray/array_descriptor.hpp>
#include <rexlib/core/hardware/content_stamp.hpp>

#include <rexlib/core/hardware/memory_resource.hpp>
#include <rexlib/core/platform/dynamic_shared_object.h>

namespace rexlib
{

class array;
class const_array_ref;


/**
 * @brief Logical representation of an operand's properties.
 *
 * This class contains the memory representation of the array data
 * (`array_descriptor`) and its placement in memory (pointer to a
 * `memory_resource`)
 *
 * A program may add the @ref content_stamp its @ref command gives an
 * input, to describe the operand as it is in one launch. The stamp takes no
 * part in the equality or in the hash of a descriptor.
 *
 * @see array
 * @see array_descriptor
 * @see content_stamp
 * @see memory_resource
 */
class operand_descriptor
{
public:
	REXLIB_API
	operand_descriptor() noexcept;

	REXLIB_API
	explicit operand_descriptor(
		const array_descriptor &descriptor,
		const memory_resource* resource = nullptr
	) noexcept;

	REXLIB_API
	explicit operand_descriptor(
		array_descriptor &&descriptor,
		const memory_resource* resource = nullptr
	) noexcept;

	REXLIB_API
	operand_descriptor(
		const strided_layout& layout,
		numerical_type data_type,
		const memory_resource* resource = nullptr
	) noexcept;

	REXLIB_API
	operand_descriptor(
		strided_layout&& layout,
		numerical_type data_type,
		const memory_resource* resource = nullptr
	) noexcept;

	REXLIB_API
	operand_descriptor(const operand_descriptor &other);
	REXLIB_API
	operand_descriptor(operand_descriptor &&other) noexcept;
	REXLIB_API
	~operand_descriptor();

	REXLIB_API
	operand_descriptor& operator=(const operand_descriptor &other);
	REXLIB_API
	operand_descriptor& operator=(operand_descriptor &&other) noexcept;

	friend bool operator==(
		const operand_descriptor &lhs,
		const operand_descriptor &rhs
	) noexcept
	{
		return
			lhs.get_array_descriptor() == rhs.get_array_descriptor() &&
			lhs.get_memory_resource() == rhs.get_memory_resource();
	}

	friend bool operator!=(
		const operand_descriptor &lhs,
		const operand_descriptor &rhs
	) noexcept
	{
		return !(lhs == rhs);
	}

	/**
	 * @brief Get the hash value for this object.
	 *
	 * @return The hash value.
	 */
	REXLIB_API
	std::size_t hash() const noexcept;

	/**
	 * @brief Get the in memory layout of the data.
	 *
	 * @return const strided_layout& The layout.
	 */
	REXLIB_API
	const strided_layout& get_layout() const noexcept;

	/**
	 * @brief Get the data type of the elements.
	 *
	 * @return numerical_type The data type.
	 */
	REXLIB_API
	numerical_type get_data_type() const noexcept;

	/**
	 * @brief Get the array descriptor.
	 *
	 * @return const array_descriptor& The array descriptor.
	 */
	REXLIB_API
	const array_descriptor& get_array_descriptor() const noexcept;

	/**
	 * @brief Set the array descriptor.
	 *
	 * @param descriptor The new array descriptor.
	 */
	REXLIB_API
	void set_array_descriptor(
		const array_descriptor &descriptor
	) noexcept;

	/**
	 * @brief Get the memory resource.
	 *
	 * @return const memory_resource* The memory resource.
	 */
	REXLIB_API
	const memory_resource* get_memory_resource() const noexcept;

	/**
	 * @brief Set the memory resource.
	 *
	 * @param resource The new memory resource.
	 */
	REXLIB_API
	void set_memory_resource(
		const memory_resource* resource
	) noexcept;

	/**
	 * @brief Set the stamp of the contents of the operand.
	 *
	 * A program does so at launch, with the stamp its command binds to the
	 * input (@ref command::get_input_stamps), on a copy of the descriptor it
	 * was built from. A descriptor that is given none holds no known
	 * contents, which is the case of every descriptor a program is built
	 * from.
	 *
	 * @param stamp The stamp of the contents.
	 */
	REXLIB_API
	void set_content_stamp(content_stamp stamp) noexcept;

	/**
	 * @brief Check whether this operand holds what another one held.
	 *
	 * A program that keeps something it made from an operand keeps the
	 * stamped descriptor of that operand beside it, and asks this of the
	 * operand of a later launch to know whether what it kept still stands.
	 *
	 * @param other The descriptor of the operand as it was.
	 * @return true This is the same memory as @p other, with the same
	 * layout and data type, and nothing has written it in between.
	 * @return false Anything else, and whenever that is not known.
	 */
	REXLIB_API
	bool has_contents_of(const operand_descriptor &other) const noexcept;

	/**
	 * @brief Construct an operand descriptor from an existing array.
	 *
	 * @param a Reference to the array from which the descriptor is
	 * deduced.
	 * @return operand_descriptor The newly constructed operand descriptor.
	 * It holds no known contents.
	 */
	REXLIB_API
	static operand_descriptor from_array(const_array_ref a) noexcept;

private:
	array_descriptor m_descriptor;
	const memory_resource* m_memory_region;
	content_stamp m_content_stamp;
};

} // namespace rexlib
