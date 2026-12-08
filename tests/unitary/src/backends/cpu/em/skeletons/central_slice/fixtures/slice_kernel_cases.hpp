// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/loops/layouts/operand_core.hpp>

#include "slice_matching_cases.hpp"

#include <array>
#include <complex>
#include <cstddef>
#include <cstdlib>
#include <limits>
#include <utility>
#include <vector>

namespace rexlib
{
namespace test
{

using kernel_shift_list = std::vector<std::array<double, 2>>;

/**
 * @brief A slice, an image, a transfer and radial weights of random
 * values, with three shifts.
 */
class slice_kernel_case
{
public:
	slice_kernel_case(
		std::size_t extent,
		std::vector<double> radial,
		unsigned seed
	)
		: m_extent(extent)
		, m_slice(make_matched_samples(extent * (extent / 2 + 1), seed))
		, m_image(make_matched_samples(extent * (extent / 2 + 1), seed + 1))
		, m_transfer(make_matched_values(extent * (extent / 2 + 1), seed + 2))
		, m_radial(std::move(radial))
		, m_shifts({ {{ 0.0, 0.0 }}, {{ 1.25, -0.5 }}, {{ -3.0, 2.75 }} })
	{
	}

	/**
	 * @brief Make every sample a match does not read not a number.
	 */
	void poison_unmatched()
	{
		const auto not_a_number = std::numeric_limits<double>::quiet_NaN();
		const auto h = m_extent / 2 + 1;
		for (std::size_t row = 0; row < m_extent; ++row)
		{
			for (std::size_t column = 0; column < h; ++column)
			{
				if (!is_matched(m_extent, m_radial, row, column))
				{
					const auto position = row * h + column;
					m_slice[position] = { not_a_number, not_a_number };
					m_image[position] = { not_a_number, not_a_number };
					m_transfer[position] = not_a_number;
				}
			}
		}
	}

	std::size_t get_extent() const { return m_extent; }
	const std::vector<std::complex<double>>& get_slice() const
	{
		return m_slice;
	}
	const std::vector<std::complex<double>>& get_image() const
	{
		return m_image;
	}
	const std::vector<double>& get_transfer() const { return m_transfer; }
	const std::vector<double>& get_radial() const { return m_radial; }
	const kernel_shift_list& get_shifts() const { return m_shifts; }

	double get_reference_power() const
	{
		return reference_match_power(m_extent, m_slice, m_transfer, m_radial);
	}

	double get_reference_cross(std::size_t shift) const
	{
		return reference_match_cross(
			m_extent,
			m_slice,
			m_image,
			m_transfer,
			m_radial,
			m_shifts[shift][0],
			m_shifts[shift][1]
		);
	}

private:
	std::size_t m_extent;
	std::vector<std::complex<double>> m_slice;
	std::vector<std::complex<double>> m_image;
	std::vector<double> m_transfer;
	std::vector<double> m_radial;
	kernel_shift_list m_shifts;
};

template <typename T>
std::vector<T> to_real_values(const std::vector<double> &values)
{
	std::vector<T> result;
	result.reserve(values.size());
	for (const auto value : values)
	{
		result.push_back(static_cast<T>(value));
	}
	return result;
}

template <typename T>
std::vector<std::complex<T>> to_complex_samples(
	const std::vector<std::complex<double>> &values
)
{
	std::vector<std::complex<T>> result;
	result.reserve(values.size());
	for (const auto &value : values)
	{
		result.emplace_back(
			static_cast<T>(value.real()),
			static_cast<T>(value.imag())
		);
	}
	return result;
}

/**
 * @brief An image stored with a step between its rows and one between its
 * columns.
 *
 * A step of 1 is contiguous, a larger one leaves elements unused in
 * between, and a negative one stores the axis backwards.
 */
template <typename T>
class placed_slice_image
{
public:
	placed_slice_image(
		const slice_kernel_case &operands,
		std::ptrdiff_t row_step,
		std::ptrdiff_t column_step
	)
		: m_extent(operands.get_extent())
		, m_row_step(row_step)
		, m_column_step(column_step)
		, m_width((m_extent / 2 + 1) * get_magnitude(column_step))
		, m_values(
			m_extent * get_magnitude(row_step) * m_width,
			std::complex<T>(T(55), T(-55))
		)
	{
		const auto h = m_extent / 2 + 1;
		const auto samples = to_complex_samples<T>(operands.get_image());
		for (std::size_t row = 0; row < m_extent; ++row)
		{
			for (std::size_t column = 0; column < h; ++column)
			{
				m_values[locate(row, column)] = samples[row * h + column];
			}
		}
	}

	const std::complex<T>* get_first() const
	{
		return m_values.data() + locate(0, 0);
	}

	cpu::operand_core get_core() const
	{
		return cpu::operand_core(
			2,
			{{ m_extent, m_extent / 2 + 1, 1 }},
			{{
				m_row_step * static_cast<std::ptrdiff_t>(m_width),
				m_column_step,
				0
			}}
		);
	}

private:
	static std::size_t get_magnitude(std::ptrdiff_t step)
	{
		return static_cast<std::size_t>(std::abs(step));
	}

	static std::size_t place(
		std::size_t index,
		std::size_t extent,
		std::ptrdiff_t step
	)
	{
		const auto forward = step > 0 ? index : extent - 1 - index;
		return forward * get_magnitude(step);
	}

	std::size_t locate(std::size_t row, std::size_t column) const
	{
		return
			place(row, m_extent, m_row_step) * m_width +
			place(column, m_extent / 2 + 1, m_column_step);
	}

	std::size_t m_extent;
	std::ptrdiff_t m_row_step;
	std::ptrdiff_t m_column_step;
	std::size_t m_width;
	std::vector<std::complex<T>> m_values;
};

/**
 * @brief Radial weights that rise with the shell, none of them 0.
 */
inline
std::vector<double> make_rising_radial(std::size_t extent)
{
	std::vector<double> result(extent / 2 + 1);
	for (std::size_t shell = 0; shell < result.size(); ++shell)
	{
		result[shell] = 0.5 + 0.25 * static_cast<double>(shell);
	}
	return result;
}

} // namespace test
} // namespace rexlib
