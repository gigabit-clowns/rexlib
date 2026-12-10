// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/elementwise/functor_elementwise_launch.hpp"

#include <rexlib/backends/portable/programs/arithmetic/modulo_functor.hpp>
#include <rexlib/ops/arithmetic/modulo_operation.hpp>

template struct rexlib::cuda::functor_elementwise_launchers<
	rexlib::ops::modulo_operation,
	rexlib::portable::modulo_functor
>;
