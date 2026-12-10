// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/elementwise/functor_elementwise_launch.hpp"

#include <rexlib/backends/portable/programs/power/power_functor.hpp>
#include <rexlib/ops/power/power_operation.hpp>

template struct rexlib::cuda::functor_elementwise_launchers<
	rexlib::ops::power_operation,
	rexlib::portable::power_functor
>;
