// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/elementwise/functor_elementwise_launch.hpp"

#include <rexlib/backends/portable/programs/trigonometric/atanh_functor.hpp>
#include <rexlib/ops/trigonometric/atanh_operation.hpp>

template struct rexlib::cuda::functor_elementwise_launchers<
	rexlib::ops::atanh_operation,
	rexlib::portable::atanh_functor
>;
