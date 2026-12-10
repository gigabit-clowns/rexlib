// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/elementwise/functor_elementwise_launch.hpp"

#include <rexlib/backends/portable/programs/bitwise/bitwise_and_functor.hpp>
#include <rexlib/ops/bitwise/bitwise_and_operation.hpp>

template struct rexlib::cuda::functor_elementwise_launchers<
	rexlib::ops::bitwise_and_operation,
	rexlib::portable::bitwise_and_functor
>;
