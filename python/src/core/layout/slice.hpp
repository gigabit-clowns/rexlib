// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <nanobind/nanobind.h>

#include <rexlib/core/layout/slice.hpp>

namespace rexlib
{

using slice_class = nanobind::class_<slice>;

slice_class declare_slice(nanobind::module_ &m);
void define_slice(slice_class &c);

} // namespace rexlib
