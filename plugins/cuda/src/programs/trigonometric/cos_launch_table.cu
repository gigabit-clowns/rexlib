// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/elementwise/functor_elementwise_launch.hpp"

#include <rexlib/backends/portable/programs/trigonometric/cos_functor.hpp>
#include <rexlib/ops/trigonometric/cos_operation.hpp>

template struct rexlib::cuda::functor_elementwise_launchers<
	rexlib::ops::cos_operation,
	rexlib::portable::cos_functor
>;
