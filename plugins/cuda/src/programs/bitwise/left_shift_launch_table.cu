// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/elementwise/functor_elementwise_launch.hpp"

#include <rexlib/backends/portable/programs/bitwise/left_shift_functor.hpp>
#include <rexlib/ops/bitwise/left_shift_operation.hpp>

template struct rexlib::cuda::functor_elementwise_launchers<
	rexlib::ops::left_shift_operation,
	rexlib::portable::left_shift_functor
>;
