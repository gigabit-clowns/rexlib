// SPDX-License-Identifier: GPL-3.0-only

#include "spectrum_tolerance.hpp"

#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/ndarray/array_descriptor.hpp>
#include <rexlib/core/ndarray/host_access.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <stdexcept>

namespace rexlib
{
namespace cuda
{

namespace
{

/// The limits of the real type of the parts.
struct real_limits
{
	double roundoff;
	double maximum;
	double subnormal;
};

template <typename T>
real_limits make_limits() noexcept
{
	return {
		std::numeric_limits<T>::epsilon() / 2.0,
		static_cast<double>(std::numeric_limits<T>::max()),
		static_cast<double>(std::numeric_limits<T>::denorm_min())
	};
}

/// An operand on the host: its extents, its strides and its first element,
/// in elements.
struct host_operand
{
	std::vector<std::size_t> extents;
	std::vector<std::ptrdiff_t> strides;
	std::ptrdiff_t offset;
	const unsigned char *base;
};

host_operand make_host_operand(const const_array_ref &array)
{
	const auto &layout = array.get_descriptor().get_layout();
	host_operand result;
	layout.get_extents(result.extents);
	layout.get_strides(result.strides);
	result.offset = layout.get_offset();
	result.base = static_cast<const unsigned char*>(get_host_data(array));
	return result;
}

/// Read a real value of the type of a part as a double.
double read_real(bool is_single, const unsigned char *element)
{
	if (is_single)
	{
		return static_cast<double>(*reinterpret_cast<const float*>(element));
	}
	return *reinterpret_cast<const double*>(element);
}

/// The offset, in elements, of a batch element of an operand whose batch
/// axes broadcast to the axes of the result, aligned to the last.
std::ptrdiff_t locate(
	const host_operand &operand,
	std::size_t batch_rank,
	const std::vector<std::size_t> &index
)
{
	std::ptrdiff_t offset = operand.offset;
	const auto leading = index.size() - batch_rank;
	for (std::size_t axis = 0; axis < batch_rank; ++axis)
	{
		if (operand.extents[axis] != 1)
		{
			offset += static_cast<std::ptrdiff_t>(index[leading + axis]) *
				operand.strides[axis];
		}
	}
	return offset;
}

} // anonymous namespace

std::vector<double> measure_translation_distances(
	const_array_ref spectrum,
	const_array_ref shift
)
{
	const auto spectrum_type = spectrum.get_descriptor().get_data_type();
	const auto shift_type = shift.get_descriptor().get_data_type();
	const bool is_single = spectrum_type == numerical_type::complex_float32;
	if (
		!(is_single && shift_type == numerical_type::float32) &&
		!(
			spectrum_type == numerical_type::complex_float64 &&
			shift_type == numerical_type::float64
		)
	)
	{
		throw std::invalid_argument(
			"measure_translation_distances: Expected a complex64 spectrum "
			"with float32 shifts, or complex128 with float64."
		);
	}
	const auto limits =
		is_single ? make_limits<float>() : make_limits<double>();

	const auto source = make_host_operand(spectrum);
	const auto shifts = make_host_operand(shift);
	if (
		source.extents.size() < 2 ||
		shifts.extents.empty() ||
		shifts.extents.back() != 2
	)
	{
		throw std::invalid_argument(
			"measure_translation_distances: Expected spectra of rank 2 or "
			"more and shifts along an axis of 2."
		);
	}
	const auto rows = source.extents[source.extents.size() - 2];
	const auto columns = source.extents.back();
	if (columns != rows / 2 + 1)
	{
		throw std::invalid_argument(
			"measure_translation_distances: Expected the core (n, n / 2 + 1)."
		);
	}

	// The batch axes of the result: those of both inputs, broadcast.
	const auto source_rank = source.extents.size() - 2;
	const auto shift_rank = shifts.extents.size() - 1;
	const auto batch_rank = std::max(source_rank, shift_rank);
	std::vector<std::size_t> batch(batch_rank, 1);
	for (std::size_t axis = 0; axis < source_rank; ++axis)
	{
		auto &extent = batch[batch_rank - source_rank + axis];
		if (source.extents[axis] != 1)
		{
			extent = source.extents[axis];
		}
	}
	for (std::size_t axis = 0; axis < shift_rank; ++axis)
	{
		auto &extent = batch[batch_rank - shift_rank + axis];
		if (shifts.extents[axis] != 1)
		{
			extent = shifts.extents[axis];
		}
	}
	std::size_t batch_count = 1;
	for (const auto extent : batch)
	{
		batch_count *= extent;
	}

	const double pi = 3.14159265358979323846;
	const double u = limits.roundoff;
	const double u_double = std::numeric_limits<double>::epsilon() / 2.0;
	const double gamma = 2.0 * u / (1.0 - 2.0 * u);
	const double device = 8.0 * pi * u + 4.0 * u;
	const double cpu = 3.0 * (u + (8.0 * pi + 4.0) * u_double) + gamma;
	const double scale = (device + cpu + 2.0 * gamma) * (1.0 + 8.0 * u);
	const double floor = 4.0 * limits.subnormal;
	const double infinity = std::numeric_limits<double>::infinity();

	const auto part_size = static_cast<std::ptrdiff_t>(is_single ? 4 : 8);
	const auto element_size = 2 * part_size;
	std::vector<double> result;
	result.reserve(batch_count * rows * columns);
	std::vector<std::size_t> index(batch_rank, 0);
	for (std::size_t element = 0; element < batch_count; ++element)
	{
		const auto shift_offset = locate(shifts, shift_rank, index);
		const auto stride = shifts.strides.back();
		const double shift_x = read_real(
			is_single,
			shifts.base + shift_offset * part_size
		);
		const double shift_y = read_real(
			is_single,
			shifts.base + (shift_offset + stride) * part_size
		);
		const bool is_shift_finite =
			std::isfinite(shift_x) && std::isfinite(shift_y);

		const auto origin = locate(source, source_rank, index);
		const auto row_stride = source.strides[source_rank];
		const auto column_stride = source.strides[source_rank + 1];
		for (std::size_t row = 0; row < rows; ++row)
		{
			for (std::size_t column = 0; column < columns; ++column)
			{
				const auto *const value = source.base + (
					origin +
					static_cast<std::ptrdiff_t>(row) * row_stride +
					static_cast<std::ptrdiff_t>(column) * column_stride
				) * element_size;
				const double real = read_real(is_single, value);
				const double imag = read_real(is_single, value + part_size);
				const double modulus = std::abs(real) + std::abs(imag);
				if (
					!is_shift_finite ||
					!std::isfinite(modulus) ||
					!(modulus * (1.0 + scale) < limits.maximum)
				)
				{
					result.push_back(infinity);
					continue;
				}
				result.push_back(modulus * scale + floor);
			}
		}

		for (std::size_t axis = batch_rank; axis-- > 0;)
		{
			if (++index[axis] < batch[axis])
			{
				break;
			}
			index[axis] = 0;
		}
	}
	return result;
}

tolerance make_translation_tolerance()
{
	return tolerance::make_within_distances(
		[] (span<const const_array_ref> inputs)
		{
			return measure_translation_distances(inputs[0], inputs[1]);
		}
	);
}

} // namespace cuda
} // namespace rexlib
