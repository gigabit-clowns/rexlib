// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <backends/cpu/em/programs/spectrum/resize_half_spectrum_2d/resize_half_spectrum_2d_kernel.hpp> // editorconfig-checker-disable-line

#include <backends/cpu/loops/indices/element_index_tags.hpp>
#include <backends/cpu/loops/layouts/operand_core.hpp>
#include <backends/cpu/loops/loop_schedule.hpp>
#include <backends/cpu/skeletons/batched_core/batched_core_layout_plan.hpp>

#include <rexlib/backends/cpu/hardware/thread_pool.hpp>
#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/layout/core_frame.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/meta/index_array.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/operation/shape_rule/core_input_indices.hpp>
#include <rexlib/core/operation/shape_rule/shape_rule_descriptor_of.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/em/ops/spectrum/resize_half_spectrum_2d_operation.hpp>

#include <algorithm>
#include <array>
#include <complex>
#include <cstddef>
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

batched_core_layout_plan make_plan(
	std::size_t spectrum_extent,
	std::size_t resized_extent
)
{
	using shape_rule_type =
		em::resize_half_spectrum_2d_operation::shape_rule_type;

	const std::vector<std::size_t> spectrum_extents = {
		spectrum_extent, spectrum_extent / 2 + 1
	};
	const std::vector<std::size_t> resized_extents = {
		resized_extent, resized_extent / 2 + 1
	};
	const auto describe = [] (const std::vector<std::size_t> &extents)
	{
		return operand_descriptor(
			strided_layout::make_contiguous_layout(make_span(extents)),
			numerical_type::complex_float32,
			nullptr
		);
	};

	const std::array<std::size_t, 2> axes = {{ 0, 1 }};
	const auto core_inputs =
		make_index_array(typename core_input_indices<shape_rule_type>::type());
	const auto output = describe(resized_extents);
	const auto input = describe(spectrum_extents);
	const auto &rule = shape_rule_descriptor_of<shape_rule_type>::get();
	return batched_core_layout_plan(
		core_frame(resized_extents, make_span(axes)),
		make_span(&output, 1),
		make_span(&input, 1),
		rule.get_input_cores(),
		rule.get_placement(),
		make_span(core_inputs.data(), core_inputs.size()),
		no_index_tag()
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
	const resize_half_spectrum_2d_kernel<complex_type> kernel(
		resized.make_core(),
		spectrum.make_core()
	);
	kernel(
		make_plan(spectrum_extent, resized_extent),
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

} // anonymous namespace

TEST_CASE(
	"resize_half_spectrum_2d_kernel should cost the elements of a result "
	"and split it by rows",
	"[resize_half_spectrum_2d_kernel]"
)
{
	auto spectrum = make_spectrum(8, grid_layout::contiguous);
	strided_grid resized(6, 4, { 4, 1 }, untouched);

	const resize_half_spectrum_2d_kernel<complex_type> kernel(
		resized.make_core(),
		spectrum.make_core()
	);

	CHECK( kernel.get_element_cost() == 24 );
	CHECK( kernel.get_inner_count() == 6 );
}

TEST_CASE(
	"resize_half_spectrum_2d_kernel should give every element the element "
	"of the spectrum at its frequency, or 0",
	"[resize_half_spectrum_2d_kernel]"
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
	"resize_half_spectrum_2d_kernel should keep the row of the negative "
	"frequency at half of an even extent, and no other at that distance",
	"[resize_half_spectrum_2d_kernel]"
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
	"resize_half_spectrum_2d_kernel should give the same elements when the "
	"threads share the rows",
	"[resize_half_spectrum_2d_kernel]"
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
