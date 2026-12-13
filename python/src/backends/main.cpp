// SPDX-License-Identifier: GPL-3.0-only

#include "main.hpp"

#include "cpu/main.hpp"

namespace rexlib
{

namespace nb = nanobind;

void bind_backends(nb::module_ &m)
{
	auto cpu_module = m.def_submodule("cpu");
	cpu::bind_cpu(cpu_module);
}

} // namespace rexlib
