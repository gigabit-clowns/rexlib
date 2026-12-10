// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/elementwise/functor_elementwise_launch.hpp"

#include <rexlib/backends/portable/programs/power/cbrt_functor.hpp>
#include <rexlib/ops/power/cbrt_operation.hpp>

template struct rexlib::cuda::functor_elementwise_launchers<
	rexlib::ops::cbrt_operation,
	rexlib::portable::cbrt_functor
>;
