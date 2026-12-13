// SPDX-License-Identifier: GPL-3.0-only

#include "fourier_scale_launch_table.hpp"

#include "../../loops/elementwise_launch.hpp"

#include <array>
#include <cstdint>

namespace rexlib
{
namespace cuda
{

namespace
{

/// Multiplies both parts of a complex element of parts of type T.
template <typename T>
class scale_functor
{
public:
	scale_functor(void *destination, const void *source, T factor) noexcept
		: m_destination(static_cast<char*>(destination))
		, m_source(static_cast<const char*>(source))
		, m_factor(factor)
	{
	}

	__device__ void operator()(
		const std::array<std::int64_t, 2> &offsets
	) const noexcept
	{
		const auto *source =
			reinterpret_cast<const T*>(m_source + offsets[1]);
		const T real = source[0];
		const T imaginary = source[1];
		auto *destination = reinterpret_cast<T*>(m_destination + offsets[0]);
		destination[0] = real * m_factor;
		destination[1] = imaginary * m_factor;
	}

private:
	char *m_destination;
	const char *m_source;
	T m_factor;
};

template <typename T>
void launch_scale(
	cudaStream_t stream,
	const launch_geometry &geometry,
	const flat_layout<2> &layout,
	void *destination,
	const void *source,
	double factor
)
{
	launch_elementwise(
		stream,
		geometry,
		layout,
		scale_functor<T>(destination, source, static_cast<T>(factor))
	);
}

fourier_scale_launch_table make_scale_table() noexcept
{
	fourier_scale_launch_table result = {};
	result[static_cast<std::size_t>(numerical_type::complex_float32)] =
		&launch_scale<float>;
	result[static_cast<std::size_t>(numerical_type::complex_float64)] =
		&launch_scale<double>;
	return result;
}

} // anonymous namespace

const fourier_scale_launch_table fourier_scale_launchers = make_scale_table();

} // namespace cuda
} // namespace rexlib
