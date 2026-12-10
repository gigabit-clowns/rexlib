// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/elementwise/functor_elementwise_launch.hpp"

#include <rexlib/backends/portable/programs/power/reciprocal_functor.hpp>
#include <rexlib/ops/power/reciprocal_operation.hpp>

template struct rexlib::cuda::functor_elementwise_launchers<
	rexlib::ops::reciprocal_operation,
	rexlib::portable::reciprocal_functor
>;
