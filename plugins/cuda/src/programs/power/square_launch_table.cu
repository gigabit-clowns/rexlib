// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/elementwise/functor_elementwise_launch.hpp"

#include <rexlib/backends/portable/programs/power/square_functor.hpp>
#include <rexlib/ops/power/square_operation.hpp>

template struct rexlib::cuda::functor_elementwise_launchers<
	rexlib::ops::square_operation,
	rexlib::portable::square_functor
>;
