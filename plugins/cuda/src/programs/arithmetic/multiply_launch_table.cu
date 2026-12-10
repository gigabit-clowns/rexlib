// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/elementwise/functor_elementwise_launch.hpp"

#include <rexlib/backends/portable/programs/arithmetic/multiply_functor.hpp>
#include <rexlib/ops/arithmetic/multiply_operation.hpp>

template struct rexlib::cuda::functor_elementwise_launchers<
	rexlib::ops::multiply_operation,
	rexlib::portable::multiply_functor
>;
