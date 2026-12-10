// SPDX-License-Identifier: GPL-3.0-only

#include "log_functor.hpp"

#include <cmath>

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T log_functor::operator()(T x) const noexcept
{
	using std::log;
	return log(x);
}

} // namespace portable
} // namespace rexlib
