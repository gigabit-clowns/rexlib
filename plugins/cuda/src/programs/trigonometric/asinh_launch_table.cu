// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/elementwise/functor_elementwise_launch.hpp"

#include <rexlib/backends/portable/programs/trigonometric/asinh_functor.hpp>
#include <rexlib/ops/trigonometric/asinh_operation.hpp>

template struct rexlib::cuda::functor_elementwise_launchers<
	rexlib::ops::asinh_operation,
	rexlib::portable::asinh_functor
>;
