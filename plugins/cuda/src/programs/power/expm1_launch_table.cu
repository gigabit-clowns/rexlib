// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/elementwise/functor_elementwise_launch.hpp"

#include <rexlib/backends/portable/programs/power/expm1_functor.hpp>
#include <rexlib/ops/power/expm1_operation.hpp>

template struct rexlib::cuda::functor_elementwise_launchers<
	rexlib::ops::expm1_operation,
	rexlib::portable::expm1_functor
>;
