// SPDX-License-Identifier: GPL-3.0-only

#include "device_core.hpp"

#include <stdexcept>

namespace rexlib
{
namespace cuda
{

device_core make_device_core(
	span<const std::size_t> extents,
	span<const std::ptrdiff_t> strides,
	std::size_t element_size
)
{
	if (extents.size() > device_core::max_rank)
	{
		throw std::invalid_argument(
			"make_device_core: The core has more axes than a kernel steps "
			"through."
		);
	}
	if (strides.size() != extents.size())
	{
		throw std::invalid_argument(
			"make_device_core: Expected a stride for every axis of the core."
		);
	}

	device_core result;
	result.set_rank(extents.size());
	for (std::size_t axis = 0; axis < extents.size(); ++axis)
	{
		result.set_axis(
			axis,
			static_cast<std::int64_t>(extents[axis]),
			static_cast<std::int64_t>(strides[axis]) *
				static_cast<std::int64_t>(element_size)
		);
	}
	return result;
}

} // namespace cuda
} // namespace rexlib
