// SPDX-License-Identifier: GPL-3.0-only

#include "main.hpp"

#include "slice.hpp"

namespace rexlib
{

namespace nb = nanobind;

void bind_layout(nb::module_ &m)
{
	auto slice = declare_slice(m);
	define_slice(slice);
}

} // namespace rexlib
