// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/elementwise/functor_elementwise_launch.hpp"

#include <rexlib/backends/portable/programs/rounding/trunc_functor.hpp>
#include <rexlib/ops/rounding/trunc_operation.hpp>

template struct rexlib::cuda::functor_elementwise_launchers<
	rexlib::ops::trunc_operation,
	rexlib::portable::trunc_functor
>;
