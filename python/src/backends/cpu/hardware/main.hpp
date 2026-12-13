// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <nanobind/nanobind.h>

namespace rexlib
{
namespace cpu
{

void bind_hardware(nanobind::module_ &m);

} // namespace cpu
} // namespace rexlib
