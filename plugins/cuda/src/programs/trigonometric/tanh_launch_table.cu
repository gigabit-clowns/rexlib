// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/elementwise/functor_elementwise_launch.hpp"

#include <rexlib/backends/portable/programs/trigonometric/tanh_functor.hpp>
#include <rexlib/ops/trigonometric/tanh_operation.hpp>

template struct rexlib::cuda::functor_elementwise_launchers<
	rexlib::ops::tanh_operation,
	rexlib::portable::tanh_functor
>;
