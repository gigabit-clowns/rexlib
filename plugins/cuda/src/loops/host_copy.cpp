// SPDX-License-Identifier: GPL-3.0-only

#include "host_copy.hpp"

#include "kernel_layout.hpp"

#include <cstdint>
#include <cstring>

namespace rexlib
{
namespace cuda
{

namespace
{

/**
 * @brief Copy the elements of one launch of a layout.
 */
void copy_launch_on_host(
	const flat_layout<2> &layout,
	std::size_t element_size,
	unsigned char *destination,
	const unsigned char *source
) noexcept
{
	const auto rank = layout.get_rank();
	const auto size = static_cast<std::int64_t>(element_size);

	// The innermost axis is a run, moved at once where both operands are
	// dense along it.
	const std::uint64_t run_length = rank == 0 ? 1 : layout.get_extent(0);
	const std::int64_t destination_step = rank == 0 ? 0 : layout.get_stride(0, 0);
	const std::int64_t source_step = rank == 0 ? 0 : layout.get_stride(1, 0);
	const bool contiguous_run = destination_step == size && source_step == size;

	std::uint64_t run_count = 1;
	for (std::size_t axis = 1; axis < rank; ++axis)
	{
		run_count *= layout.get_extent(axis);
	}

	for (std::uint64_t run = 0; run < run_count; ++run)
	{
		auto destination_offset = layout.get_offset(0);
		auto source_offset = layout.get_offset(1);
		auto remainder = run;
		for (std::size_t axis = 1; axis < rank; ++axis)
		{
			const auto position = static_cast<std::int64_t>(
				remainder % layout.get_extent(axis)
			);
			remainder /= layout.get_extent(axis);
			destination_offset += position * layout.get_stride(0, axis);
			source_offset += position * layout.get_stride(1, axis);
		}

		if (contiguous_run)
		{
			std::memmove(
				destination + destination_offset,
				source + source_offset,
				run_length * element_size
			);
			continue;
		}

		for (std::uint64_t i = 0; i < run_length; ++i)
		{
			const auto step = static_cast<std::int64_t>(i);
			std::memmove(
				destination + destination_offset + step * destination_step,
				source + source_offset + step * source_step,
				element_size
			);
		}
	}
}

} // anonymous namespace

void copy_on_host(
	const kernel_layout &layout,
	std::size_t element_size,
	void *destination,
	const void *source
) noexcept
{
	auto *destination_bytes = static_cast<unsigned char*>(destination);
	const auto *source_bytes = static_cast<const unsigned char*>(source);
	const auto launch_count = layout.get_launch_count();
	for (std::size_t launch = 0; launch < launch_count; ++launch)
	{
		copy_launch_on_host(
			layout.make_flat_layout<2>(launch),
			element_size,
			destination_bytes,
			source_bytes
		);
	}
}

} // namespace cuda
} // namespace rexlib
