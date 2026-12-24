// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/elementwise/functor_elementwise_launch.hpp"

#include <rexlib/backends/portable/programs/power/abs2_functor.hpp>
#include <rexlib/ops/power/abs2_operation.hpp>

template struct rexlib::cuda::functor_elementwise_launchers<
	rexlib::ops::abs2_operation,
	rexlib::portable::abs2_functor
>;
