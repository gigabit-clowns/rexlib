// SPDX-License-Identifier: GPL-3.0-only

#include "main.hpp"

#include "arithmetic.hpp"
#include "cast.hpp"
#include "creation.hpp"
#include "fourier.hpp"
#include "reshaping.hpp"
#include "transfer.hpp"

namespace rexlib
{

namespace nb = nanobind;

void bind_functional(nb::module_ &m)
{
	bind_arithmetic(m);
	bind_cast(m);
	bind_creation(m);
	bind_fourier(m);
	bind_reshaping(m);
	bind_transfer(m);
}

} // namespace rexlib
