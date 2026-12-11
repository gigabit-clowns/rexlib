// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/core/layout/counter_layout.hpp>

#include <sstream>
#include <stdexcept>
#include <vector>

namespace rexlib
{

strided_layout make_counter_layout(span<const std::size_t> extents)
{
	std::vector<std::ptrdiff_t> strides(extents.size());

	std::ptrdiff_t stride = 1;
	for (std::size_t axis = extents.size(); axis > 0; --axis)
	{
		strides[axis - 1] = stride;
		stride *= static_cast<std::ptrdiff_t>(extents[axis - 1]);
	}

	return strided_layout::make_custom_layout(extents, make_span(strides));
}

strided_layout make_counter_layout(
	span<const std::size_t> extents,
	span<const std::size_t> counted_axes
)
{
	for (std::size_t i = 0; i < counted_axes.size(); ++i)
	{
		if (counted_axes[i] >= extents.size())
		{
			std::ostringstream oss;
			oss << "make_counter_layout: Axis " << counted_axes[i]
				<< " is out of range for a rank of " << extents.size()
				<< ".";
			throw std::out_of_range(oss.str());
		}
		if (i > 0 && counted_axes[i] <= counted_axes[i - 1])
		{
			throw std::invalid_argument(
				"make_counter_layout: The counted axes are not ascending "
				"without repetitions."
			);
		}
	}

	std::vector<std::ptrdiff_t> strides(extents.size(), 0);

	std::ptrdiff_t stride = 1;
	for (std::size_t i = counted_axes.size(); i > 0; --i)
	{
		const auto axis = counted_axes[i - 1];
		strides[axis] = stride;
		stride *= static_cast<std::ptrdiff_t>(extents[axis]);
	}

	return strided_layout::make_custom_layout(extents, make_span(strides));
}

} // namespace rexlib
