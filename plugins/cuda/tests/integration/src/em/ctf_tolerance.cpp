// SPDX-License-Identifier: GPL-3.0-only

#include "ctf_tolerance.hpp"

#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/ndarray/array_descriptor.hpp>
#include <rexlib/core/ndarray/host_access.hpp>
#include <rexlib/em/parameters/ctf_optics/make_ctf_phase_coefficients.hpp>

#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <stdexcept>

namespace rexlib
{
namespace cuda
{

namespace
{

/// The unit roundoff and the greatest finite value of a type.
struct real_limits
{
	double roundoff;
	double maximum;
};

real_limits get_limits(numerical_type type)
{
	switch (type)
	{
	case numerical_type::float32:
		return {
			std::numeric_limits<float>::epsilon() / 2.0,
			static_cast<double>(std::numeric_limits<float>::max())
		};
	case numerical_type::float64:
		return {
			std::numeric_limits<double>::epsilon() / 2.0,
			std::numeric_limits<double>::max()
		};
	default:
		throw std::invalid_argument(
			"measure_ctf_distances: Expected float32 or float64."
		);
	}
}

/// Read a parameter as a double.
double read_parameter(numerical_type type, const unsigned char *element)
{
	if (type == numerical_type::float32)
	{
		return static_cast<double>(*reinterpret_cast<const float*>(element));
	}
	return *reinterpret_cast<const double*>(element);
}

/// The frequency of a row or a column of n samples.
double get_frequency(std::size_t index, std::size_t extent)
{
	return index < (extent + 1) / 2
		? static_cast<double>(index)
		: static_cast<double>(index) - static_cast<double>(extent);
}

} // anonymous namespace

ctf_distance::ctf_distance(
	numerical_type type,
	const portable::ctf_phase_coefficients &coefficients,
	std::size_t rank,
	const std::array<double, 4> &values
)
{
	const auto limits = get_limits(type);
	const double roundings = rank == 1 ? 4.0 : 6.0;
	m_gamma = roundings * limits.roundoff /
		(1.0 - roundings * limits.roundoff);
	m_epsilon = 2.0 * limits.roundoff;
	m_maximum = limits.maximum;

	const double scale = coefficients.get_defocus_scale();
	m_defocus = rank == 1
		? scale * values[0]
		: scale * 0.5 * (values[0] + values[1]);
	m_aberration = coefficients.get_aberration();
	m_phase = (rank == 1 ? values[1] : values[3]) +
		coefficients.get_amplitude_phase();
	const double half_difference = rank == 1
		? 0.0
		: scale * 0.5 * (values[0] - values[1]);
	m_axial = rank == 1
		? 0.0
		: half_difference * std::cos(2.0 * values[2]);
	m_diagonal = rank == 1
		? 0.0
		: 2.0 * half_difference * std::sin(2.0 * values[2]);
}

double ctf_distance::operator()(double k_x, double k_y) const noexcept
{
	const double s = k_x * k_x + k_y * k_y;
	const double cast = std::abs(m_axial * (k_x * k_x - k_y * k_y)) +
		std::abs(m_diagonal * k_x * k_y);
	const double terms = std::abs(m_defocus * s) +
		std::abs(m_aberration * s * s) + std::abs(m_phase) + cast;
	if (!(terms * (1.0 + m_gamma) < m_maximum))
	{
		return std::numeric_limits<double>::infinity();
	}
	return 2.0 * m_gamma * terms + m_epsilon * cast + 3.0 * m_epsilon;
}

std::vector<double> measure_ctf_distances(
	numerical_type type,
	const_array_ref parameters,
	std::size_t rank,
	std::size_t extent,
	const em::ctf_optics &optics,
	double pixel_size
)
{
	// Throws for a type that is not float32 or float64.
	get_limits(type);
	if (rank != 1 && rank != 2)
	{
		throw std::invalid_argument(
			"measure_ctf_distances: Expected a rank of 1 or 2."
		);
	}
	const auto &layout = parameters.get_descriptor().get_layout();
	std::vector<std::size_t> extents;
	std::vector<std::ptrdiff_t> strides;
	layout.get_extents(extents);
	layout.get_strides(strides);
	const std::size_t count = rank == 1 ? 2 : 4;
	if (extents.empty() || extents.back() != count)
	{
		throw std::invalid_argument(
			"measure_ctf_distances: Expected the parameters along the last "
			"axis."
		);
	}

	const auto coefficients =
		em::make_ctf_phase_coefficients(optics, pixel_size, extent);
	const auto *const base =
		static_cast<const unsigned char*>(get_host_data(parameters));
	const auto element_size =
		static_cast<std::ptrdiff_t>(get_size(type));
	const auto batch_rank = extents.size() - 1;
	std::size_t batch = 1;
	for (std::size_t axis = 0; axis < batch_rank; ++axis)
	{
		batch *= extents[axis];
	}
	const std::size_t columns = extent / 2 + 1;
	const std::size_t rows = rank == 1 ? 1 : extent;

	std::vector<double> result;
	result.reserve(batch * rows * columns);
	std::vector<std::size_t> index(batch_rank, 0);
	for (std::size_t element = 0; element < batch; ++element)
	{
		std::ptrdiff_t offset = layout.get_offset();
		for (std::size_t axis = 0; axis < batch_rank; ++axis)
		{
			offset += static_cast<std::ptrdiff_t>(index[axis]) * strides[axis];
		}
		std::array<double, 4> values{};
		for (std::size_t i = 0; i < count; ++i)
		{
			values[i] = read_parameter(
				type,
				base + (offset + static_cast<std::ptrdiff_t>(i) *
					strides.back()) * element_size
			);
		}
		const ctf_distance distance(type, coefficients, rank, values);
		for (std::size_t row = 0; row < rows; ++row)
		{
			const double k_y = rank == 1 ? 0.0 : get_frequency(row, extent);
			for (std::size_t column = 0; column < columns; ++column)
			{
				result.push_back(
					distance(static_cast<double>(column), k_y)
				);
			}
		}

		for (std::size_t axis = batch_rank; axis-- > 0;)
		{
			if (++index[axis] < extents[axis])
			{
				break;
			}
			index[axis] = 0;
		}
	}
	return result;
}

tolerance make_ctf_tolerance(
	numerical_type type,
	std::size_t rank,
	std::size_t extent,
	const em::ctf_optics &optics,
	double pixel_size
)
{
	return tolerance::make_within_distances(
		[type, rank, extent, optics, pixel_size]
			(span<const const_array_ref> inputs)
		{
			return measure_ctf_distances(
				type,
				inputs[0],
				rank,
				extent,
				optics,
				pixel_size
			);
		}
	);
}

} // namespace cuda
} // namespace rexlib
