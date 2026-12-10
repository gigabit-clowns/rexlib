// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/elementwise/functor_elementwise_launch.hpp"

#include <rexlib/backends/portable/programs/power/log2_functor.hpp>
#include <rexlib/ops/power/log2_operation.hpp>

template struct rexlib::cuda::functor_elementwise_launchers<
	rexlib::ops::log2_operation,
	rexlib::portable::log2_functor
>;
