// SPDX-License-Identifier: GPL-3.0-only

#include "main.hpp"

#include "arithmetic.hpp"
#include "bitwise.hpp"
#include "cast.hpp"
#include "compare.hpp"
#include "complex.hpp"
#include "creation.hpp"
#include "floating_point.hpp"
#include "fourier.hpp"
#include "indexing.hpp"
#include "linalg.hpp"
#include "logical.hpp"
#include "power.hpp"
#include "random.hpp"
#include "reduction.hpp"
#include "reshaping.hpp"
#include "rounding.hpp"
#include "selection.hpp"
#include "sorting.hpp"
#include "transfer.hpp"
#include "trigonometric.hpp"
#include "view.hpp"

namespace rexlib
{

namespace nb = nanobind;

void bind_functional(nb::module_ &m)
{
	bind_arithmetic(m);
	bind_bitwise(m);
	bind_cast(m);
	bind_compare(m);
	bind_complex(m);
	bind_creation(m);
	bind_floating_point(m);
	bind_fourier(m);
	bind_indexing(m);
	bind_linalg(m);
	bind_logical(m);
	bind_power(m);
	bind_random(m);
	bind_reduction(m);
	bind_reshaping(m);
	bind_rounding(m);
	bind_selection(m);
	bind_sorting(m);
	bind_transfer(m);
	bind_trigonometric(m);
	bind_view(m);
}

} // namespace rexlib
