// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/elementwise/functor_elementwise_launch.hpp"

#include <rexlib/backends/portable/programs/arithmetic/subtract_functor.hpp>
#include <rexlib/ops/arithmetic/subtract_operation.hpp>

template struct rexlib::cuda::functor_elementwise_launchers<
	rexlib::ops::subtract_operation,
	rexlib::portable::subtract_functor
>;
