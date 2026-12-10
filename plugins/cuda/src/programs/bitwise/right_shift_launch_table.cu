// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/elementwise/functor_elementwise_launch.hpp"

#include <rexlib/backends/portable/programs/bitwise/right_shift_functor.hpp>
#include <rexlib/ops/bitwise/right_shift_operation.hpp>

template struct rexlib::cuda::functor_elementwise_launchers<
	rexlib::ops::right_shift_operation,
	rexlib::portable::right_shift_functor
>;
