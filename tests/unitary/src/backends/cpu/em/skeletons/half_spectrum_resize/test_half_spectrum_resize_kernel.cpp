// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/generators/catch_generators_range.hpp>

#include <backends/cpu/em/skeletons/half_spectrum_resize/half_spectrum_resize_kernel.hpp> // editorconfig-checker-disable-line

#include <backends/cpu/loops/indices/element_index_tags.hpp>
#include <backends/cpu/loops/loop_schedule.hpp>

#include <core/layout/operand_core.hpp>

#include <rexlib/backends/cpu/hardware/thread_pool.hpp>
#include <rexlib/core/dispatch/batched_core_layout_plan.hpp>
#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/layout/core_frame.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/meta/index_array.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/operation/shape_rule/core_input_indices.hpp>
#include <rexlib/core/operation/shape_rule/shape_rule_descriptor_of.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/em/ops/spectrum/resize_half_spectrum_2d_operation.hpp>
#include <rexlib/em/ops/spectrum/resize_half_spectrum_3d_operation.hpp>

#include <algorithm>
#include <complex>
#include <cstddef>
#include <numeric>
#include <utility>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;

namespace
{

using complex_type = std::complex<float>;
using stride_pair_type = std::pair<std::ptrdiff_t, std::ptrdiff_t>;

const complex_type untouched(-7.0F, -7.0F);

// A grid of rows and columns stored with a stride along each axis, of any
// sign. Every element starts as the value given.
class strided_grid
{
public:
	strided_grid(
		std::size_t row_count,
		std::size_t column_count,
		stride_pair_type strides,
		complex_type value
	)
		: m_row_count(row_count)
		, m_column_count(column_count)
		, m_strides(strides)
		, m_first(0)
	{
		const auto last_row =
			static_cast<std::ptrdiff_t>(row_count - 1) * strides.first;
		const auto last_column =
			static_cast<std::ptrdiff_t>(column_count - 1) * strides.second;
		const auto lowest =
			std::min<std::ptrdiff_t>(last_row, 0) +
			std::min<std::ptrdiff_t>(last_column, 0);
		const auto highest =
			std::max<std::ptrdiff_t>(last_row, 0) +
			std::max<std::ptrdiff_t>(last_column, 0);
		m_first = -lowest;
		m_storage.assign(
			static_cast<std::size_t>(highest - lowest + 1),
			value
		);
	}

	complex_type* get_first() noexcept
	{
		return m_storage.data() + m_first;
	}

	complex_type& at(std::size_t row, std::size_t column)
	{
		return get_first()[
			static_cast<std::ptrdiff_t>(row) * m_strides.first +
			static_cast<std::ptrdiff_t>(column) * m_strides.second
		];
	}

	operand_core make_core() const noexcept
	{
		return operand_core(
			2,
			{{ m_row_count, m_column_count, 1 }},
			{{ m_strides.first, m_strides.second, 0 }}
		);
	}

private:
	std::size_t m_row_count;
	std::size_t m_column_count;
	stride_pair_type m_strides;
	std::ptrdiff_t m_first;
	std::vector<complex_type> m_storage;
};

// The strides of a grid of the given columns, by the name of its layout.
enum class grid_layout
{
	contiguous,
	spaced_rows,
	spaced_columns,
	reversed_rows,
	reversed_columns,
	transposed
};

stride_pair_type make_strides(
	grid_layout layout,
	std::size_t row_count,
	std::size_t column_count
)
{
	const auto rows = static_cast<std::ptrdiff_t>(row_count);
	const auto columns = static_cast<std::ptrdiff_t>(column_count);
	switch (layout)
	{
		case grid_layout::spaced_rows:
			return { columns + 3, 1 };
		case grid_layout::spaced_columns:
			return { 2 * columns + 1, 2 };
		case grid_layout::reversed_rows:
			return { -columns, 1 };
		case grid_layout::reversed_columns:
			return { columns, -1 };
		case grid_layout::transposed:
			return { 1, rows };
		case grid_layout::contiguous:
		default:
			return { columns, 1 };
	}
}

// The half spectrum of an image of the extent given, with a different
// element at every frequency, none of them 0.
strided_grid make_spectrum(std::size_t extent, grid_layout layout)
{
	const auto column_count = extent / 2 + 1;
	strided_grid result(
		extent,
		column_count,
		make_strides(layout, extent, column_count),
		untouched
	);
	for (std::size_t row = 0; row < extent; ++row)
	{
		for (std::size_t column = 0; column < column_count; ++column)
		{
			result.at(row, column) = complex_type(
				static_cast<float>(row + 1),
				static_cast<float>(column + 1)
			);
		}
	}
	return result;
}

// The signed frequency of a row of a half spectrum of the extent given.
std::ptrdiff_t frequency_of(std::size_t row, std::size_t extent)
{
	return row < (extent + 1) / 2
		? static_cast<std::ptrdiff_t>(row)
		: static_cast<std::ptrdiff_t>(row) -
			static_cast<std::ptrdiff_t>(extent);
}

// The element of a half spectrum of the extent given at a frequency, or 0
// when the spectrum does not hold the frequency.
complex_type sample(
	strided_grid &spectrum,
	std::size_t extent,
	std::ptrdiff_t k_y,
	std::size_t k_x
)
{
	const auto signed_extent = static_cast<std::ptrdiff_t>(extent);
	const auto lowest = -(signed_extent / 2);
	const auto highest = (signed_extent - 1) / 2;
	if (k_y < lowest || k_y > highest || k_x > extent / 2)
	{
		return complex_type();
	}

	const auto row = k_y >= 0 ? k_y : k_y + signed_extent;
	return spectrum.at(static_cast<std::size_t>(row), k_x);
}

// The extents of the half spectrum of a signal of the axes and the extent
// given.
std::vector<std::size_t> half_spectrum_extents(
	std::size_t rank,
	std::size_t extent
)
{
	std::vector<std::size_t> extents(rank, extent);
	extents.back() = extent / 2 + 1;
	return extents;
}

template <typename Op>
batched_core_layout_plan make_plan(
	std::size_t rank,
	std::size_t spectrum_extent,
	std::size_t resized_extent
)
{
	using shape_rule_type = typename Op::shape_rule_type;

	const auto describe = [] (const std::vector<std::size_t> &extents)
	{
		return operand_descriptor(
			strided_layout::make_contiguous_layout(make_span(extents)),
			numerical_type::complex_float32,
			nullptr
		);
	};

	const auto resized_extents = half_spectrum_extents(rank, resized_extent);
	std::vector<std::size_t> axes(rank);
	std::iota(axes.begin(), axes.end(), std::size_t(0));
	const auto core_inputs =
		make_index_array(typename core_input_indices<shape_rule_type>::type());
	const auto output = describe(resized_extents);
	const auto input = describe(half_spectrum_extents(rank, spectrum_extent));
	const auto &rule = shape_rule_descriptor_of<shape_rule_type>::get();
	return batched_core_layout_plan(
		core_frame(resized_extents, make_span(axes)),
		make_span(&output, 1),
		make_span(&input, 1),
		rule.get_input_cores(),
		rule.get_placement(),
		make_span(core_inputs.data(), core_inputs.size()),
		batched_core_indexing::none
	);
}

// Resize a spectrum of the extent given into a grid of the layout given.
strided_grid resize(
	strided_grid &spectrum,
	std::size_t spectrum_extent,
	std::size_t resized_extent,
	grid_layout resized_layout,
	const loop_schedule &schedule
)
{
	const auto column_count = resized_extent / 2 + 1;
	strided_grid resized(
		resized_extent,
		column_count,
		make_strides(resized_layout, resized_extent, column_count),
		untouched
	);
	const half_spectrum_resize_kernel<complex_type> kernel(
		resized.make_core(),
		spectrum.make_core()
	);
	kernel(
		make_plan<em::resize_half_spectrum_2d_operation>(
			2,
			spectrum_extent,
			resized_extent
		),
		schedule,
		resized.get_first(),
		spectrum.get_first()
	);
	return resized;
}

// Check that every element of a resized spectrum is the element of the
// spectrum at its frequency, or 0.
void check_resized(
	strided_grid &resized,
	std::size_t resized_extent,
	strided_grid &spectrum,
	std::size_t spectrum_extent
)
{
	std::size_t wrong_count = 0;
	for (std::size_t row = 0; row < resized_extent; ++row)
	{
		const auto k_y = frequency_of(row, resized_extent);
		for (std::size_t k_x = 0; k_x <= resized_extent / 2; ++k_x)
		{
			const auto expected = sample(spectrum, spectrum_extent, k_y, k_x);
			wrong_count += resized.at(row, k_x) != expected ? 1 : 0;
		}
	}
	CHECK( wrong_count == 0 );
}

// The row of a half spectrum of the extent given at a frequency along a
// full axis, or -1 when the spectrum does not hold the frequency.
std::ptrdiff_t find_row(std::ptrdiff_t frequency, std::size_t extent)
{
	for (std::size_t row = 0; row < extent; ++row)
	{
		if (frequency_of(row, extent) == frequency)
		{
			return static_cast<std::ptrdiff_t>(row);
		}
	}
	return -1;
}

// Resize the contiguous half spectrum of a volume into a contiguous one.
std::vector<complex_type> resize_volume(
	const std::vector<complex_type> &spectrum,
	std::size_t spectrum_extent,
	std::size_t resized_extent,
	const loop_schedule &schedule
)
{
	const auto make_core = [] (std::size_t extent)
	{
		const auto columns = static_cast<std::ptrdiff_t>(extent / 2 + 1);
		const auto rows = static_cast<std::ptrdiff_t>(extent);
		return operand_core(
			3,
			{{ extent, extent, extent / 2 + 1 }},
			{{ rows * columns, columns, 1 }}
		);
	};
	const half_spectrum_resize_kernel<complex_type> kernel(
		make_core(resized_extent),
		make_core(spectrum_extent)
	);
	std::vector<complex_type> resized(
		resized_extent * resized_extent * (resized_extent / 2 + 1),
		untouched
	);
	kernel(
		make_plan<em::resize_half_spectrum_3d_operation>(
			3,
			spectrum_extent,
			resized_extent
		),
		schedule,
		resized.data(),
		spectrum.data()
	);
	return resized;
}

// The contiguous half spectrum of a volume of the extent given, with a
// different element at every frequency, none of them 0.
std::vector<complex_type> make_volume_spectrum(std::size_t extent)
{
	std::vector<complex_type> result(extent * extent * (extent / 2 + 1));
	for (std::size_t i = 0; i < result.size(); ++i)
	{
		result[i] = complex_type(static_cast<float>(i + 1), -1.0F);
	}
	return result;
}

// Check that every element of the resized spectrum of a volume is the
// element of the spectrum at its frequency, or 0.
void check_resized_volume(
	const std::vector<complex_type> &resized,
	std::size_t resized_extent,
	const std::vector<complex_type> &spectrum,
	std::size_t spectrum_extent
)
{
	const auto resized_columns = resized_extent / 2 + 1;
	const auto columns = spectrum_extent / 2 + 1;
	std::size_t wrong_count = 0;
	for (std::size_t i = 0; i < resized.size(); ++i)
	{
		const auto k_x = i % resized_columns;
		const auto row = i / resized_columns % resized_extent;
		const auto plane = i / resized_columns / resized_extent;
		const auto source_row =
			find_row(frequency_of(row, resized_extent), spectrum_extent);
		const auto source_plane =
			find_row(frequency_of(plane, resized_extent), spectrum_extent);
		complex_type expected;
		if (source_row >= 0 && source_plane >= 0 && k_x < columns)
		{
			expected = spectrum[
				(static_cast<std::size_t>(source_plane) * spectrum_extent +
				static_cast<std::size_t>(source_row)) * columns + k_x
			];
		}
		wrong_count += resized[i] != expected ? 1 : 0;
	}
	CHECK( wrong_count == 0 );
}

} // anonymous namespace

TEST_CASE(
	"half_spectrum_resize_kernel should cost the elements of a result "
	"and split it by rows",
	"[half_spectrum_resize_kernel]"
)
{
	auto spectrum = make_spectrum(8, grid_layout::contiguous);
	strided_grid resized(6, 4, { 4, 1 }, untouched);

	const half_spectrum_resize_kernel<complex_type> kernel(
		resized.make_core(),
		spectrum.make_core()
	);

	CHECK( kernel.get_element_cost() == 24 );
	CHECK( kernel.get_inner_count() == 6 );
}

TEST_CASE(
	"half_spectrum_resize_kernel should give every element the element "
	"of the spectrum at its frequency, or 0",
	"[half_spectrum_resize_kernel]"
)
{
	const auto extents = GENERATE(
		std::make_pair(std::size_t(8), std::size_t(6)),
		std::make_pair(std::size_t(8), std::size_t(5)),
		std::make_pair(std::size_t(7), std::size_t(4)),
		std::make_pair(std::size_t(7), std::size_t(5)),
		std::make_pair(std::size_t(6), std::size_t(8)),
		std::make_pair(std::size_t(5), std::size_t(8)),
		std::make_pair(std::size_t(6), std::size_t(9)),
		std::make_pair(std::size_t(5), std::size_t(9)),
		std::make_pair(std::size_t(8), std::size_t(8)),
		std::make_pair(std::size_t(7), std::size_t(7)),
		std::make_pair(std::size_t(1), std::size_t(1)),
		std::make_pair(std::size_t(1), std::size_t(4)),
		std::make_pair(std::size_t(4), std::size_t(1)),
		std::make_pair(std::size_t(2), std::size_t(3)),
		std::make_pair(std::size_t(3), std::size_t(2))
	);
	const auto spectrum_layout = GENERATE(
		grid_layout::contiguous,
		grid_layout::spaced_rows,
		grid_layout::spaced_columns,
		grid_layout::reversed_rows,
		grid_layout::reversed_columns,
		grid_layout::transposed
	);
	const auto resized_layout = GENERATE(
		grid_layout::contiguous,
		grid_layout::spaced_rows,
		grid_layout::spaced_columns,
		grid_layout::reversed_rows,
		grid_layout::reversed_columns,
		grid_layout::transposed
	);
	auto spectrum = make_spectrum(extents.first, spectrum_layout);

	auto resized = resize(
		spectrum,
		extents.first,
		extents.second,
		resized_layout,
		loop_schedule()
	);

	check_resized(resized, extents.second, spectrum, extents.first);
}

TEST_CASE(
	"half_spectrum_resize_kernel should keep the row of the negative "
	"frequency at half of an even extent, and no other at that distance",
	"[half_spectrum_resize_kernel]"
)
{
	SECTION( "a smaller even extent" )
	{
		auto spectrum = make_spectrum(8, grid_layout::contiguous);

		auto resized =
			resize(spectrum, 8, 6, grid_layout::contiguous, loop_schedule());

		// The frequency -3 is the row 5 of the spectrum and the row 3 of
		// the result.
		CHECK( resized.at(3, 0) == spectrum.at(5, 0) );
		CHECK( resized.at(3, 3) == spectrum.at(5, 3) );
	}

	SECTION( "a larger extent" )
	{
		auto spectrum = make_spectrum(6, grid_layout::contiguous);

		auto resized =
			resize(spectrum, 6, 8, grid_layout::contiguous, loop_schedule());

		// The frequency -3 is the row 3 of the spectrum and the row 5 of
		// the result. The frequency 3 is the row 3 of the result.
		CHECK( resized.at(5, 0) == spectrum.at(3, 0) );
		CHECK( resized.at(5, 3) == spectrum.at(3, 3) );
		CHECK( resized.at(3, 0) == complex_type() );
		CHECK( resized.at(3, 3) == complex_type() );
	}
}

TEST_CASE(
	"half_spectrum_resize_kernel should give the same elements when the "
	"threads share the rows",
	"[half_spectrum_resize_kernel]"
)
{
	// Rows of several hundred elements, so that a grain of work holds a few
	// of them and every thread takes several grains.
	const auto resized_extent = GENERATE(std::size_t(1024), std::size_t(300));
	const std::size_t spectrum_extent = 700;
	auto spectrum = make_spectrum(spectrum_extent, grid_layout::contiguous);
	thread_pool threads(4);

	auto resized = resize(
		spectrum,
		spectrum_extent,
		resized_extent,
		grid_layout::contiguous,
		loop_schedule(threads, 1)
	);

	check_resized(resized, resized_extent, spectrum, spectrum_extent);
}

TEST_CASE(
	"half_spectrum_resize_kernel should cost the elements of the spectrum of "
	"a volume and split it by the rows of its planes",
	"[half_spectrum_resize_kernel]"
)
{
	const half_spectrum_resize_kernel<complex_type> kernel(
		operand_core(3, {{ 6, 6, 4 }}, {{ 24, 4, 1 }}),
		operand_core(3, {{ 8, 8, 5 }}, {{ 40, 5, 1 }})
	);

	CHECK( kernel.get_element_cost() == 144 );
	CHECK( kernel.get_inner_count() == 36 );
}

TEST_CASE(
	"half_spectrum_resize_kernel should resize the spectrum of a volume",
	"[half_spectrum_resize_kernel]"
)
{
	const auto spectrum_extent = GENERATE(range<std::size_t>(1, 8));
	const auto resized_extent = GENERATE(range<std::size_t>(1, 8));
	const auto spectrum = make_volume_spectrum(spectrum_extent);

	const auto resized = resize_volume(
		spectrum,
		spectrum_extent,
		resized_extent,
		loop_schedule()
	);

	INFO( spectrum_extent << " to " << resized_extent );
	check_resized_volume(resized, resized_extent, spectrum, spectrum_extent);
}

TEST_CASE(
	"half_spectrum_resize_kernel should keep the plane and the row of the "
	"negative frequency at half of an even extent of a volume, and no other "
	"at that distance",
	"[half_spectrum_resize_kernel]"
)
{
	// The frequency -2 is the index 2 of an extent of 4 and the index 4 of
	// an extent of 6, of which the index 2 is the frequency 2.
	const auto spectrum = make_volume_spectrum(4);

	const auto resized = resize_volume(spectrum, 4, 6, loop_schedule());

	const auto at = [&] (std::size_t z, std::size_t y, std::size_t x)
	{
		return resized[(z * 6 + y) * 4 + x];
	};
	CHECK( at(4, 4, 2) == spectrum[(2 * 4 + 2) * 3 + 2] );
	CHECK( at(4, 1, 0) == spectrum[(2 * 4 + 1) * 3] );
	CHECK( at(1, 4, 0) == spectrum[(1 * 4 + 2) * 3] );
	CHECK( at(2, 1, 0) == complex_type() );
	CHECK( at(1, 2, 0) == complex_type() );
	CHECK( at(2, 4, 0) == complex_type() );
}

TEST_CASE(
	"half_spectrum_resize_kernel should follow the strides of the spectrum "
	"of a volume",
	"[half_spectrum_resize_kernel]"
)
{
	// Both spectra have their planes along the most local axis. The result
	// is that of contiguous ones with its axes in reverse order.
	const std::size_t n = 4;
	const std::size_t m = 5;
	const std::size_t n_columns = n / 2 + 1;
	const std::size_t m_columns = m / 2 + 1;
	const auto spectrum = make_volume_spectrum(n);
	std::vector<complex_type> reversed_spectrum(spectrum.size());
	for (std::size_t i = 0; i < spectrum.size(); ++i)
	{
		const auto x = i % n_columns;
		const auto y = i / n_columns % n;
		const auto z = i / n_columns / n;
		reversed_spectrum[(x * n + y) * n + z] = spectrum[i];
	}
	std::vector<complex_type> reversed(m * m * m_columns, untouched);
	const half_spectrum_resize_kernel<complex_type> kernel(
		operand_core(3, {{ m, m, m_columns }}, {{ 1, 5, 25 }}),
		operand_core(3, {{ n, n, n_columns }}, {{ 1, 4, 16 }})
	);

	kernel(
		make_plan<em::resize_half_spectrum_3d_operation>(3, n, m),
		loop_schedule(),
		reversed.data(),
		reversed_spectrum.data()
	);

	std::vector<complex_type> resized(reversed.size());
	for (std::size_t i = 0; i < resized.size(); ++i)
	{
		const auto x = i % m_columns;
		const auto y = i / m_columns % m;
		const auto z = i / m_columns / m;
		resized[i] = reversed[(x * m + y) * m + z];
	}
	check_resized_volume(resized, m, spectrum, n);
}

TEST_CASE(
	"half_spectrum_resize_kernel should give the same elements when the "
	"threads share the rows of a volume",
	"[half_spectrum_resize_kernel]"
)
{
	const auto resized_extent = GENERATE(std::size_t(80), std::size_t(41));
	const std::size_t spectrum_extent = 60;
	const auto spectrum = make_volume_spectrum(spectrum_extent);
	thread_pool threads(4);

	const auto resized = resize_volume(
		spectrum,
		spectrum_extent,
		resized_extent,
		loop_schedule(threads, 1)
	);

	check_resized_volume(resized, resized_extent, spectrum, spectrum_extent);
}
