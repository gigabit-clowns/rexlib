// SPDX-License-Identifier: GPL-3.0-only

#include "weight_precision.hpp"

namespace rexlib
{
namespace em
{

namespace nb = nanobind;

weight_precision_class declare_weight_precision(nb::module_ &m)
{
	return weight_precision_class(m, "WeightPrecision");
}

void define_weight_precision(weight_precision_class &c)
{
	c
		.value("exact", weight_precision::exact)
		.value("coarse", weight_precision::coarse);
}

} // namespace em
} // namespace rexlib
