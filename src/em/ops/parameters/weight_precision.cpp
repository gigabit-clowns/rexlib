// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/em/ops/parameters/weight_precision.hpp>

namespace rexlib
{
namespace em
{

const char* to_string(weight_precision precision) noexcept
{
	switch (precision)
	{
	case weight_precision::exact: return "exact";
	case weight_precision::coarse: return "coarse";
	default: return "";
	}
}

std::ostream& operator<<(std::ostream &os, weight_precision precision)
{
	return os << to_string(precision);
}

} // namespace em
} // namespace rexlib
