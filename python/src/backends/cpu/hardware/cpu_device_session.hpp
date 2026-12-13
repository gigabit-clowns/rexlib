// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <nanobind/nanobind.h>

namespace rexlib
{
namespace cpu
{

void bind_cpu_device_session(nanobind::module_ &m);

} // namespace cpu
} // namespace rexlib
