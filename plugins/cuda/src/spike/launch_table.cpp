// SPDX-License-Identifier: GPL-3.0-only

#include "launch_table.hpp"

namespace rexlib
{
namespace cuda
{
namespace spike
{

bool launch_binary(
	const binary_launch_table &table,
	numerical_type type,
	cudaStream_t stream,
	std::size_t count,
	void *result,
	const void *x,
	const void *y
)
{
	const auto launcher = table[static_cast<std::size_t>(type)];
	if (launcher == nullptr)
	{
		return false;
	}

	launcher(stream, count, result, x, y);
	return true;
}

} // namespace spike
} // namespace cuda
} // namespace rexlib
