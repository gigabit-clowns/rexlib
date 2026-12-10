// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/elementwise/functor_elementwise_launch.hpp"

#include <rexlib/backends/portable/programs/arithmetic/negate_functor.hpp>
#include <rexlib/ops/arithmetic/negate_operation.hpp>

template struct rexlib::cuda::functor_elementwise_launchers<
	rexlib::ops::negate_operation,
	rexlib::portable::negate_functor
>;
