// SPDX-License-Identifier: GPL-3.0-only

#include "main.hpp"

#include "alignment.hpp"
#include "optics.hpp"
#include "preprocessing.hpp"
#include "projection.hpp"
#include "reconstruction.hpp"
#include "spectrum.hpp"

namespace rexlib
{
namespace em
{

namespace nb = nanobind;

void bind_functional(nb::module_ &m)
{
	bind_alignment(m);
	bind_optics(m);
	bind_preprocessing(m);
	bind_projection(m);
	bind_reconstruction(m);
	bind_spectrum(m);
}

} // namespace em
} // namespace rexlib
