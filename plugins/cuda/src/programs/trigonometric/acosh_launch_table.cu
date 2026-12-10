// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/elementwise/functor_elementwise_launch.hpp"

#include <rexlib/backends/portable/programs/trigonometric/acosh_functor.hpp>
#include <rexlib/ops/trigonometric/acosh_operation.hpp>

template struct rexlib::cuda::functor_elementwise_launchers<
	rexlib::ops::acosh_operation,
	rexlib::portable::acosh_functor
>;
