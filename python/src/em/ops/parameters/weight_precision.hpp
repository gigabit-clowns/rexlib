// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <nanobind/nanobind.h>

#include <rexlib/em/ops/parameters/weight_precision.hpp>

namespace rexlib
{
namespace em
{

using weight_precision_class = nanobind::enum_<weight_precision>;

weight_precision_class declare_weight_precision(nanobind::module_ &m);
void define_weight_precision(weight_precision_class &c);

} // namespace em
} // namespace rexlib
