// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/elementwise/functor_elementwise_launch.hpp"

#include <rexlib/backends/portable/programs/trigonometric/sinh_functor.hpp>
#include <rexlib/ops/trigonometric/sinh_operation.hpp>

template struct rexlib::cuda::functor_elementwise_launchers<
	rexlib::ops::sinh_operation,
	rexlib::portable::sinh_functor
>;
