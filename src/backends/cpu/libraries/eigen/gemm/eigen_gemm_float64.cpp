// SPDX-License-Identifier: GPL-3.0-only

#include <backends/cpu/libraries/eigen/gemm/eigen_gemm_impl.hpp>

#include <rexlib/core/numerical/fixed_width_float.hpp>

namespace rexlib
{
namespace cpu
{

REXLIB_INSTANTIATE_EIGEN_GEMM(float64_t);

} // namespace cpu
} // namespace rexlib
