// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/elementwise/functor_elementwise_launch.hpp"

#include <rexlib/backends/portable/programs/logical/logical_not_functor.hpp>
#include <rexlib/ops/logical/logical_not_operation.hpp>

template struct rexlib::cuda::functor_elementwise_launchers<
	rexlib::ops::logical_not_operation,
	rexlib::portable::logical_not_functor
>;
