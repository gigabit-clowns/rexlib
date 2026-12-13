// SPDX-License-Identifier: GPL-3.0-only

#include "main.hpp"

#include "hardware/main.hpp"

namespace rexlib
{
namespace cpu
{

namespace nb = nanobind;

void bind_cpu(nb::module_ &m)
{
	auto hardware_module = m.def_submodule("hardware");
	bind_hardware(hardware_module);
}

} // namespace cpu
} // namespace rexlib
