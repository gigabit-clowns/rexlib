// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/elementwise/functor_elementwise_launch.hpp"

#include <rexlib/backends/portable/programs/rounding/ceil_functor.hpp>
#include <rexlib/ops/rounding/ceil_operation.hpp>

template struct rexlib::cuda::functor_elementwise_launchers<
	rexlib::ops::ceil_operation,
	rexlib::portable::ceil_functor
>;
