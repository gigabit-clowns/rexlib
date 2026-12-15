// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <backends/cpu/em/skeletons/central_slice/slice_extraction_kernel.hpp> // editorconfig-checker-disable-line

#include <backends/cpu/loops/loop_schedule.hpp>

#include "fixtures/slice_extraction_cases.hpp"

#include <boost/math/constants/constants.hpp>

#include <array>
#include <cmath>
#include <complex>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;
using namespace rexlib::test;

namespace
{

using complex_type = std::complex<double>;
using transform_type = std::array<double, 12>;

const transform_type identity = {{
	1, 0, 0, 0,
	0, 1, 0, 0,
	0, 0, 1, 0
}};

/**
 * @brief The signed frequency of a row of a slice of n rows.
 */
std::ptrdiff_t frequency_of(std::size_t row, std::size_t n)
{
	return row < (n + 1) / 2
		? static_cast<std::ptrdiff_t>(row)
		: static_cast<std::ptrdiff_t>(row) - static_cast<std::ptrdiff_t>(n);
}

std::size_t shell_of(std::ptrdiff_t k_x, std::ptrdiff_t k_y)
{
	const auto radius = std::sqrt(static_cast<double>(k_x * k_x + k_y * k_y));
	return static_cast<std::size_t>(std::floor(radius + 0.5));
}

/**
 * @brief Whether the frequency of an element of a slice of extent n is
 * extracted: within the last shell and not a Nyquist frequency.
 */
bool is_extracted(std::ptrdiff_t k_x, std::ptrdiff_t k_y, std::size_t n)
{
	const auto half = static_cast<std::ptrdiff_t>(n / 2);
	if (n % 2 == 0 && (k_x == half || std::abs(k_y) == half))
	{
		return false;
	}

	return shell_of(k_x, k_y) <= n / 2;
}

complex_type phase_of(double turns)
{
	const auto angle = 2 * boost::math::constants::pi<double>() * turns;
	return complex_type(std::cos(angle), std::sin(angle));
}

operand_core make_slice_core(std::size_t n)
{
	const auto h = n / 2 + 1;
	return operand_core(
		2, {{ n, h, 1 }}, {{ static_cast<std::ptrdiff_t>(h), 1, 0 }}
	);
}

operand_core make_volume_core(std::size_t n)
{
	const auto h = n / 2 + 1;
	return operand_core(
		3,
		{{ n, n, h }},
		{{
			static_cast<std::ptrdiff_t>(n * h),
			static_cast<std::ptrdiff_t>(h),
			1
		}}
	);
}

operand_core make_transform_core()
{
	return operand_core(2, {{ 3, 4, 1 }}, {{ 4, 1, 0 }});
}

/**
 * @brief Extract one slice of extent n from a contiguous volume, with
 * contiguous operands.
 */
std::vector<complex_type> extract(
	const em::gridding_window &window,
	std::size_t n,
	std::size_t volume_extent,
	const std::vector<complex_type> &volume,
	const transform_type &transform,
	const std::vector<double> &radial_weights
)
{
	const slice_extraction_kernel<double> kernel(
		window,
		make_slice_core(n),
		make_volume_core(volume_extent),
		make_transform_core(),
		1
	);
	std::vector<complex_type> slice(n * (n / 2 + 1), complex_type(-7, -7));
	kernel(
		loop_schedule(),
		slice.data(),
		make_prepared_volume(volume, volume_extent, kernel.get_guard()),
		transform.data(),
		radial_weights.data()
	);
	return slice;
}

} // anonymous namespace

TEST_CASE(
	"slice_extraction_kernel should cost a window of voxels per element of "
	"a slice, and split a slice by rows",
	"[slice_extraction_kernel]"
)
{
	const slice_extraction_kernel<float> nearest(
		em::gridding_window::nearest(),
		make_slice_core(8),
		make_volume_core(16),
		make_transform_core(),
		1
	);
	const slice_extraction_kernel<float> linear(
		em::gridding_window::linear(),
		make_slice_core(8),
		make_volume_core(16),
		make_transform_core(),
		1
	);

	CHECK( nearest.get_element_cost() == 8 * 5 );
	CHECK( linear.get_element_cost() == 8 * 5 * 8 );
	CHECK( nearest.get_inner_count() == 8 );
	CHECK( linear.get_inner_count() == 8 );
}

TEST_CASE(
	"slice_extraction_kernel should copy the central plane of a volume of "
	"the extent of the slice, weighted by shell, and write 0 at the "
	"frequencies that are not extracted",
	"[slice_extraction_kernel]"
)
{
	const auto n = GENERATE(as<std::size_t>(), 7, 8);
	const auto h = n / 2 + 1;
	const auto volume = make_half_spectrum(n, 3);
	std::vector<double> radial_weights(h);
	for (std::size_t shell = 0; shell < h; ++shell)
	{
		radial_weights[shell] = 1.0 + static_cast<double>(shell);
	}
	radial_weights[2] = 0.0;

	const auto slice = extract(
		em::gridding_window::nearest(), n, n, volume, identity, radial_weights
	);

	// The phase of the origin of the slice cancels that of the volume.
	for (std::size_t row = 0; row < n; ++row)
	for (std::size_t column = 0; column < h; ++column)
	{
		const auto k_x = static_cast<std::ptrdiff_t>(column);
		const auto k_y = frequency_of(row, n);
		const auto shell = shell_of(k_x, k_y);
		const auto &value = slice[row * h + column];
		INFO( "n " << n << " frequency (" << k_x << ", " << k_y << ")" );
		if (is_extracted(k_x, k_y, n) && shell != 2)
		{
			const auto expected =
				radial_weights[shell] *
				volume[voxel_position(n, 0, row, column)];
			CHECK( std::abs(value - expected) <= 1e-12 );
		}
		else
		{
			CHECK( value == complex_type(0, 0) );
		}
	}
}

TEST_CASE(
	"slice_extraction_kernel should write 0 beyond the last shell with a "
	"weight",
	"[slice_extraction_kernel]"
)
{
	const std::size_t n = 8;
	const auto h = n / 2 + 1;
	const auto volume = make_half_spectrum(n, 3);
	const std::vector<double> radial_weights = { 1.0, 1.0, 1.0, 0.0, 0.0 };

	const auto slice = extract(
		em::gridding_window::linear(), n, n, volume, identity, radial_weights
	);

	for (std::size_t row = 0; row < n; ++row)
	for (std::size_t column = 0; column < h; ++column)
	{
		const auto k_x = static_cast<std::ptrdiff_t>(column);
		const auto k_y = frequency_of(row, n);
		const auto &value = slice[row * h + column];
		INFO( "frequency (" << k_x << ", " << k_y << ")" );
		if (shell_of(k_x, k_y) <= 2)
		{
			const auto expected = volume[voxel_position(n, 0, row, column)];
			CHECK( std::abs(value - expected) <= 1e-12 );
		}
		else
		{
			CHECK( value == complex_type(0, 0) );
		}
	}
}

TEST_CASE(
	"slice_extraction_kernel should write a slice of zeros when no shell "
	"has a weight",
	"[slice_extraction_kernel]"
)
{
	const std::size_t n = 8;
	const auto volume = make_half_spectrum(n, 3);

	const auto slice = extract(
		em::gridding_window::linear(),
		n,
		n,
		volume,
		identity,
		std::vector<double>(n / 2 + 1, 0.0)
	);

	CHECK( slice == std::vector<complex_type>(slice.size()) );
}

TEST_CASE(
	"slice_extraction_kernel should read a padded volume at the "
	"frequencies of the slice times the ratio of the extents, through the "
	"rows of the transform",
	"[slice_extraction_kernel]"
)
{
	// The image x axis is the volume z axis, reversed, and the image y
	// axis the volume y axis. The frequency k reads the voxel
	// (0, 2 k_y, -2 k_x), whose phase is 1, with the phase of the origin
	// of the slice.
	const std::size_t n = 8;
	const std::size_t volume_extent = 16;
	const auto h = n / 2 + 1;
	const auto volume = make_half_spectrum(volume_extent, 7);
	const transform_type transform = {{
		0, 0, -1, 0,
		0, 1, 0, 0,
		1, 0, 0, 0
	}};

	const auto slice = extract(
		em::gridding_window::linear(),
		n,
		volume_extent,
		volume,
		transform,
		std::vector<double>(h, 1.0)
	);

	for (std::size_t row = 0; row < n; ++row)
	for (std::size_t column = 0; column < h; ++column)
	{
		const auto k_x = static_cast<std::ptrdiff_t>(column);
		const auto k_y = frequency_of(row, n);
		if (!is_extracted(k_x, k_y, n))
		{
			continue;
		}

		const auto sign = (k_x + k_y) % 2 == 0 ? 1.0 : -1.0;
		const auto expected = sign * volume[
			voxel_position(
				volume_extent,
				stored_index_of(-2 * k_x, volume_extent),
				stored_index_of(2 * k_y, volume_extent),
				0
			)
		];
		INFO( "frequency (" << k_x << ", " << k_y << ")" );
		CHECK( std::abs(slice[row * h + column] - expected) <= 1e-12 );
	}
}

TEST_CASE(
	"slice_extraction_kernel should read the conjugate of the opposite "
	"voxel when the transform mirrors the x axis",
	"[slice_extraction_kernel]"
)
{
	const std::size_t n = 7;
	const auto h = n / 2 + 1;
	const auto volume = make_half_spectrum(n, 9);
	const transform_type transform = {{
		-1, 0, 0, 0,
		0, 1, 0, 0,
		0, 0, 1, 0
	}};

	const auto slice = extract(
		em::gridding_window::nearest(),
		n,
		n,
		volume,
		transform,
		std::vector<double>(h, 1.0)
	);

	// The frequency k reads the voxel (-k_x, k_y, 0), the conjugate of the
	// stored voxel (k_x, -k_y, 0). The phase of that voxel is
	// exp(2 pi i 3 (-k_x + k_y) / 7), and that of the slice
	// exp(-2 pi i 3 (k_x + k_y) / 7).
	for (std::size_t row = 0; row < n; ++row)
	for (std::size_t column = 0; column < h; ++column)
	{
		const auto k_x = static_cast<std::ptrdiff_t>(column);
		const auto k_y = frequency_of(row, n);
		if (!is_extracted(k_x, k_y, n))
		{
			continue;
		}

		const auto voxel = k_x == 0
			? volume[voxel_position(n, 0, row, 0)]
			: std::conj(
				volume[
					voxel_position(n, 0, stored_index_of(-k_y, n), column)
				]
			);
		const auto expected =
			phase_of(-6.0 * static_cast<double>(k_x) / 7.0) * voxel;
		INFO( "frequency (" << k_x << ", " << k_y << ")" );
		CHECK( std::abs(slice[row * h + column] - expected) <= 1e-12 );
	}
}

TEST_CASE(
	"slice_extraction_kernel should move the image by the translation of "
	"the transform",
	"[slice_extraction_kernel]"
)
{
	const std::size_t n = 8;
	const auto h = n / 2 + 1;
	const auto volume = make_half_spectrum(n, 11);
	auto transform = identity;
	transform[3] = 1.25;
	transform[7] = -2.5;

	const auto slice = extract(
		em::gridding_window::nearest(),
		n,
		n,
		volume,
		transform,
		std::vector<double>(h, 1.0)
	);

	for (std::size_t row = 0; row < n; ++row)
	for (std::size_t column = 0; column < h; ++column)
	{
		const auto k_x = static_cast<std::ptrdiff_t>(column);
		const auto k_y = frequency_of(row, n);
		if (!is_extracted(k_x, k_y, n))
		{
			continue;
		}

		const auto turns = -(
			1.25 * static_cast<double>(k_x) - 2.5 * static_cast<double>(k_y)
		) / static_cast<double>(n);
		const auto expected =
			phase_of(turns) * volume[voxel_position(n, 0, row, column)];
		INFO( "frequency (" << k_x << ", " << k_y << ")" );
		CHECK( std::abs(slice[row * h + column] - expected) <= 1e-12 );
	}
}

TEST_CASE(
	"slice_extraction_kernel should follow the strides of its operands",
	"[slice_extraction_kernel]"
)
{
	const std::size_t n = 6;
	const std::size_t volume_extent = 8;
	const auto h = n / 2 + 1;
	const auto volume_h = volume_extent / 2 + 1;
	const auto window = em::gridding_window::linear();
	const auto volume = make_half_spectrum(volume_extent, 13);
	const transform_type transform = {{
		0.62, -0.71, 0.48, 1.3,
		0.55, 0.83, -0.21, -0.7,
		-0.37, 0.12, 0.94, 0.0
	}};
	const std::vector<double> radial_weights = { 1.0, 0.5, 2.0, 0.25 };

	// The volume, read through its prepared form, and the radial weights
	// hold every other element of their arrays. The transform is stored by
	// columns, and the slice by columns too.
	std::vector<complex_type> wide_volume(8 * volume.size());
	for (std::size_t z = 0; z < volume_extent; ++z)
	for (std::size_t y = 0; y < volume_extent; ++y)
	for (std::size_t x = 0; x < volume_h; ++x)
	{
		const auto position =
			((2 * z) * (2 * volume_extent) + 2 * y) * (2 * volume_h) + 2 * x;
		wide_volume[position] = volume[voxel_position(volume_extent, z, y, x)];
	}
	std::vector<double> transposed_transform(12);
	for (std::size_t row = 0; row < 3; ++row)
	for (std::size_t column = 0; column < 4; ++column)
	{
		transposed_transform[column * 3 + row] = transform[row * 4 + column];
	}
	std::vector<double> wide_radial(2 * h);
	for (std::size_t shell = 0; shell < h; ++shell)
	{
		wide_radial[2 * shell] = radial_weights[shell];
	}

	const auto volume_row = static_cast<std::ptrdiff_t>(2 * volume_h);
	const slice_extraction_kernel<double> kernel(
		window,
		operand_core(
			2, {{ n, h, 1 }}, {{ 1, static_cast<std::ptrdiff_t>(n), 0 }}
		),
		operand_core(
			3,
			{{ volume_extent, volume_extent, volume_h }},
			{{
				2 * static_cast<std::ptrdiff_t>(2 * volume_extent) * volume_row,
				2 * volume_row,
				2
			}}
		),
		operand_core(2, {{ 3, 4, 1 }}, {{ 1, 3, 0 }}),
		2
	);
	prepared_slice_volume<double> prepared(volume_extent, kernel.get_guard());
	prepared.fill(
		wide_volume.data(),
		{{
			2 * static_cast<std::ptrdiff_t>(2 * volume_extent) * volume_row,
			2 * volume_row,
			2
		}},
		loop_schedule()
	);
	std::vector<complex_type> transposed_slice(n * h);
	kernel(
		loop_schedule(),
		transposed_slice.data(),
		prepared,
		transposed_transform.data(),
		wide_radial.data()
	);

	const auto expected =
		extract(window, n, volume_extent, volume, transform, radial_weights);
	for (std::size_t row = 0; row < n; ++row)
	for (std::size_t column = 0; column < h; ++column)
	{
		INFO( "element (" << row << ", " << column << ")" );
		CHECK(
			transposed_slice[column * n + row] == expected[row * h + column]
		);
	}
}
