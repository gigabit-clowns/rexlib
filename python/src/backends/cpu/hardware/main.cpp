// SPDX-License-Identifier: GPL-3.0-only

#include "main.hpp"

#include "cpu_device_session.hpp"

namespace rexlib
{
namespace cpu
{

namespace nb = nanobind;

void bind_hardware(nb::module_ &m)
{
	bind_cpu_device_session(m);
}

} // namespace cpu
} // namespace rexlib
