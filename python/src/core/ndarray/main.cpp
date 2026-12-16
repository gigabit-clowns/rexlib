// SPDX-License-Identifier: GPL-3.0-only

#include "main.hpp"

#include "array.hpp"
#include "array_descriptor.hpp"
#include "array_wait.hpp"
#include "dlpack.hpp"

namespace rexlib
{

namespace nb = nanobind;

void bind_ndarray(nb::module_ &m)
{
	auto array = declare_array(m);
	auto array_descriptor = declare_array_descriptor(m);

	define_array(array);
	define_array_descriptor(array_descriptor, m);

	bind_array_wait(m);
	bind_dlpack(m);
}

} // namespace rexlib
