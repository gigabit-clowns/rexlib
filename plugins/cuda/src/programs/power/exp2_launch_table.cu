// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/elementwise/functor_elementwise_launch.hpp"

#include <rexlib/backends/portable/programs/power/exp2_functor.hpp>
#include <rexlib/ops/power/exp2_operation.hpp>

template struct rexlib::cuda::functor_elementwise_launchers<
	rexlib::ops::exp2_operation,
	rexlib::portable::exp2_functor
>;
