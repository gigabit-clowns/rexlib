// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/core/ndarray/array_wait.hpp>

#include <rexlib/core/ndarray/access_hazard_tracker.hpp>
#include <rexlib/core/ndarray/const_array_ref.hpp>

#include <stdexcept>

namespace rexlib
{

void wait(const_array_ref array)
{
	if (array.get_storage() == nullptr)
	{
		throw std::invalid_argument(
			"wait: The array is not initialized."
		);
	}

	array.get_access_hazard_tracker()->wait(read_write);
}

} // namespace rexlib
