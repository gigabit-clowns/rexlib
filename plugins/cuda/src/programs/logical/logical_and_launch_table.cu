// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/elementwise/functor_elementwise_launch.hpp"

#include <rexlib/backends/portable/programs/logical/logical_and_functor.hpp>
#include <rexlib/ops/logical/logical_and_operation.hpp>

template struct rexlib::cuda::functor_elementwise_launchers<
	rexlib::ops::logical_and_operation,
	rexlib::portable::logical_and_functor
>;
