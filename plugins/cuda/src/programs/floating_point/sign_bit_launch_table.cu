// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/elementwise/functor_elementwise_launch.hpp"

#include <rexlib/backends/portable/programs/floating_point/sign_bit_functor.hpp>
#include <rexlib/ops/floating_point/sign_bit_operation.hpp>

template struct rexlib::cuda::functor_elementwise_launchers<
	rexlib::ops::sign_bit_operation,
	rexlib::portable::sign_bit_functor
>;
