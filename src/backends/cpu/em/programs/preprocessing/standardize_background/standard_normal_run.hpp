// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/numerical/elementary_run_functions.hpp>

#include <cstddef>
#include <cstdint>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Draws standard normal values at a run of counters, evaluating their
 * functions in vector form.
 *
 * A value is the one @ref portable::standard_normal draws from the same bits,
 * within the errors of the logarithm, the sine and the cosine. It depends on
 * the key and on its counter alone.
 */
class standard_normal_run
{
public:
	/**
	 * @brief Construct the draws.
	 */
	standard_normal_run();

	/**
	 * @brief Draw the values at some counters.
	 *
	 * Neighbours in the run that share a pair compute it once.
	 *
	 * @param key The key.
	 * @param counters The counter of each value.
	 * @param count The number of values.
	 * @param values Receives the values.
	 */
	void operator()(
		std::uint64_t key,
		const std::uint64_t *counters,
		std::size_t count,
		double *values
	) const;

private:
	unary_run_function<double> m_log;
	sincos_run_function<double> m_sincos;
};

} // namespace cpu
} // namespace rexlib

#include "standard_normal_run.inl"
