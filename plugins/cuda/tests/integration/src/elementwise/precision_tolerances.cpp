// SPDX-License-Identifier: GPL-3.0-only

#include "precision_tolerances.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>

#include <vector>

namespace rexlib
{
namespace cuda
{

elementwise_subject::tolerances_maker make_tolerances_by_precision(
	std::size_t output_count,
	const precision_tolerances &real,
	const precision_tolerances &complex
)
{
	return [output_count, real, complex] (numerical_type type)
	{
		switch (type)
		{
		case numerical_type::float16:
			return std::vector<tolerance>(output_count, real.in_half);
		case numerical_type::float32:
			return std::vector<tolerance>(output_count, real.in_single);
		case numerical_type::float64:
			return std::vector<tolerance>(output_count, real.in_double);
		case numerical_type::complex_float16:
			return std::vector<tolerance>(output_count, complex.in_half);
		case numerical_type::complex_float32:
			return std::vector<tolerance>(output_count, complex.in_single);
		case numerical_type::complex_float64:
			return std::vector<tolerance>(output_count, complex.in_double);
		default:
			return std::vector<tolerance>(output_count);
		}
	};
}

} // namespace cuda
} // namespace rexlib
