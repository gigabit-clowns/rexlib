// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/elementwise/functor_elementwise_launch.hpp"

#include <rexlib/backends/portable/programs/arithmetic/floor_divide_functor.hpp>
#include <rexlib/ops/arithmetic/floor_divide_operation.hpp>

template struct rexlib::cuda::functor_elementwise_launchers<
	rexlib::ops::floor_divide_operation,
	rexlib::portable::floor_divide_functor
>;
