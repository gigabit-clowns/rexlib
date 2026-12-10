// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/elementwise/functor_elementwise_launch.hpp"

#include <rexlib/backends/portable/programs/power/log10_functor.hpp>
#include <rexlib/ops/power/log10_operation.hpp>

template struct rexlib::cuda::functor_elementwise_launchers<
	rexlib::ops::log10_operation,
	rexlib::portable::log10_functor
>;
