// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/ndarray/array_descriptor.hpp>
#include <rexlib/core/ndarray/const_array_ref.hpp>
#include <rexlib/core/ndarray/host_access.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>

#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <stdexcept>
#include <vector>

namespace rexlib
{
namespace cuda
{

/**
 * @brief An operand of an operation read on the host by a bound of its
 * outputs: its batch, which broadcasts against those of the others, and
 * its core.
 */
class host_operand
{
public:
	/**
	 * @brief Constructor.
	 *
	 * @param array The operand, in host memory.
	 * @param core_rank The trailing axes of its core.
	 * @throws std::invalid_argument If the operand has fewer axes than its
	 * core.
	 */
	host_operand(const const_array_ref &array, std::size_t core_rank)
		: m_type(array.get_descriptor().get_data_type())
		, m_base(static_cast<const unsigned char*>(get_host_data(array)))
		, m_offset(array.get_descriptor().get_layout().get_offset())
		, m_core_rank(core_rank)
	{
		const auto &layout = array.get_descriptor().get_layout();
		layout.get_extents(m_extents);
		layout.get_strides(m_strides);
		if (m_extents.size() < core_rank)
		{
			throw std::invalid_argument(
				"host_operand: An operand has fewer axes than its core."
			);
		}
	}

	numerical_type get_type() const noexcept
	{
		return m_type;
	}

	std::size_t get_batch_rank() const noexcept
	{
		return m_extents.size() - m_core_rank;
	}

	std::size_t get_extent(std::size_t axis) const noexcept
	{
		return m_extents[axis];
	}

	/// Where the core is at a position of the broadcast batch.
	std::ptrdiff_t locate(const std::vector<std::size_t> &batch) const
	{
		const auto rank = get_batch_rank();
		const auto skip = batch.size() - rank;
		auto offset = m_offset;
		for (std::size_t axis = 0; axis < rank; ++axis)
		{
			const auto index = m_extents[axis] == 1 ? 0 : batch[skip + axis];
			offset += static_cast<std::ptrdiff_t>(index) * m_strides[axis];
		}
		return offset;
	}

	/// The row-major index, among the elements of its own batch, of the
	/// element at a position of the broadcast batch.
	std::size_t get_batch_index(const std::vector<std::size_t> &batch) const
	{
		const auto rank = get_batch_rank();
		const auto skip = batch.size() - rank;
		std::size_t result = 0;
		for (std::size_t axis = 0; axis < rank; ++axis)
		{
			const auto index = m_extents[axis] == 1 ? 0 : batch[skip + axis];
			result = result * m_extents[axis] + index;
		}
		return result;
	}

	/// The stride of a core axis, in elements.
	std::ptrdiff_t get_core_stride(std::size_t axis) const noexcept
	{
		return m_strides[get_batch_rank() + axis];
	}

	double read_real(std::ptrdiff_t offset) const
	{
		const auto size = static_cast<std::ptrdiff_t>(get_size(m_type));
		const auto *element = m_base + offset * size;
		if (m_type == numerical_type::float32)
		{
			return static_cast<double>(
				*reinterpret_cast<const float*>(element)
			);
		}
		return *reinterpret_cast<const double*>(element);
	}

	std::complex<double> read_complex(std::ptrdiff_t offset) const
	{
		const auto size = static_cast<std::ptrdiff_t>(get_size(m_type));
		const auto *element = m_base + offset * size;
		if (m_type == numerical_type::complex_float32)
		{
			const auto *parts = reinterpret_cast<const float*>(element);
			return {
				static_cast<double>(parts[0]),
				static_cast<double>(parts[1])
			};
		}
		const auto *parts = reinterpret_cast<const double*>(element);
		return { parts[0], parts[1] };
	}

	/// The moduli of the parts of a complex element, which bound its
	/// modulus within a factor of sqrt(2) and do not overflow.
	std::array<double, 2> read_parts(std::ptrdiff_t offset) const
	{
		const auto value = read_complex(offset);
		return {{ std::abs(value.real()), std::abs(value.imag()) }};
	}

private:
	numerical_type m_type;
	const unsigned char *m_base;
	std::ptrdiff_t m_offset;
	std::size_t m_core_rank;
	std::vector<std::size_t> m_extents;
	std::vector<std::ptrdiff_t> m_strides;
};

} // namespace cuda
} // namespace rexlib
