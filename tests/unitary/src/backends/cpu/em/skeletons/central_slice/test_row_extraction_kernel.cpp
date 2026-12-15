// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <backends/cpu/em/skeletons/central_slice/row_extraction_kernel.hpp>

#include <backends/cpu/em/parameters/gridding_window/triangle_window.hpp>

#include "fixtures/slice_extraction_cases.hpp"

#include <complex>
#include <cstddef>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;
using namespace rexlib::test;
using Catch::Matchers::WithinAbs;

namespace
{

using kernel_type = row_extraction_kernel<double, triangle_window>;
using complex_type = std::complex<double>;

const std::size_t cube_extent = 8;
const std::size_t cube_half = cube_extent / 2 + 1;

/// Enough guard planes for every sample of the cases to read in place.
const std::size_t wide_guard = 3;

std::size_t index(std::size_t z, std::size_t y, std::size_t x)
{
	return voxel_position(cube_extent, z, y, x);
}

/**
 * @brief Extract one sample, of the frequency 0 of a slice, at a frequency
 * of the volume, with a radial weight and phases of 1, from a form with
 * @p guard guard planes.
 */
complex_type extract_at(
	const std::vector<complex_type> &volume,
	const volume_frequency &target,
	std::size_t guard = wide_guard
)
{
	const triangle_window window;
	const auto prepared = make_prepared_volume(volume, cube_extent, guard);
	kernel_type kernel(window, prepared);

	std::vector<complex_type> samples = { complex_type(-7, -7) };
	const std::vector<complex_type> phases = { complex_type(1, 0) };
	const std::vector<double> radial = { 1.0 };
	kernel.extract(
		extraction_row<double>(
			0,
			target,
			{{ 0, 0, 0 }},
			samples.data(),
			1,
			phases.data(),
			complex_type(1, 0),
			radial.data(),
			1,
			0
		),
		0,
		1
	);
	return samples[0];
}

const std::ptrdiff_t row_count = 100;
const volume_frequency case_row_base = {{ -3.9, 2.2, -1.1 }};
const volume_frequency case_row_step = {{ 0.08, -0.05, 0.03 }};

/**
 * @brief Extract a row of samples that crosses the edges of the volume and
 * the end of a chunk, with radial weights and phases of 1.
 *
 * @param volume The contiguous half spectrum of the volume.
 * @param guard The number of guard planes of its form.
 */
std::vector<complex_type> extract_row(
	std::size_t volume_extent,
	const std::vector<complex_type> &volume,
	std::size_t guard,
	const volume_frequency &base,
	const volume_frequency &step
)
{
	const triangle_window window;
	const auto prepared = make_prepared_volume(volume, volume_extent, guard);
	kernel_type kernel(window, prepared);

	std::vector<complex_type> samples(static_cast<std::size_t>(row_count));
	const std::vector<complex_type> phases(
		samples.size(), complex_type(1, 0)
	);
	const std::vector<double> radial(samples.size(), 1.0);
	kernel.extract(
		extraction_row<double>(
			0,
			base,
			step,
			samples.data(),
			1,
			phases.data(),
			complex_type(1, 0),
			radial.data(),
			1,
			row_count - 1
		),
		0,
		row_count
	);
	return samples;
}

/**
 * @brief Check a row of samples against the sum over the full spectrum.
 */
void check_row_against_reference(
	std::size_t volume_extent,
	std::size_t guard,
	const volume_frequency &base = case_row_base,
	const volume_frequency &step = case_row_step
)
{
	const auto volume = make_half_spectrum(volume_extent, 5);
	const auto samples = extract_row(volume_extent, volume, guard, base, step);

	for (std::ptrdiff_t k = 0; k < row_count; ++k)
	{
		const auto position = static_cast<double>(k);
		const auto expected = reference_trilinear_sample(
			volume,
			volume_extent,
			{{
				base[0] + position * step[0],
				base[1] + position * step[1],
				base[2] + position * step[2]
			}}
		);
		INFO(
			"extent " << volume_extent << ", guard " << guard <<
			", sample " << k
		);
		CHECK(
			std::abs(samples[static_cast<std::size_t>(k)] - expected) <= 1e-12
		);
	}
}

} // anonymous namespace

TEST_CASE(
	"row_extraction_kernel should sum the eight voxels around a sample with "
	"the weights of the window",
	"[row_extraction_kernel]"
)
{
	std::vector<complex_type> volume(cube_extent * cube_extent * cube_half);
	volume[index(7, 2, 1)] = complex_type(0, 3);
	volume[index(0, 3, 2)] = complex_type(4, 0);

	// The sample lies between x = 1 and 2, y = 2 and 3, z = -1 and 0. The
	// sign of the voxel (1, 2, -1), stored at z = 7, is positive, and the
	// sign of (2, 3, 0) negative.
	const auto value = extract_at(volume, {{ 1.25, 2.5, -0.75 }});

	CHECK_THAT( value.real(), WithinAbs(-4 * 0.25 * 0.5 * 0.25, 1e-12) );
	CHECK_THAT( value.imag(), WithinAbs(3 * 0.75 * 0.5 * 0.75, 1e-12) );
}

TEST_CASE(
	"row_extraction_kernel should read a voxel below x = 0 as the "
	"conjugate of its opposite",
	"[row_extraction_kernel]"
)
{
	std::vector<complex_type> volume(cube_extent * cube_extent * cube_half);
	volume[index(7, 2, 1)] = complex_type(0, 3);
	volume[index(0, 3, 2)] = complex_type(4, 0);

	// The opposite of the sample of the previous case.
	const auto value = extract_at(volume, {{ -1.25, -2.5, 0.75 }});

	CHECK_THAT( value.real(), WithinAbs(-4 * 0.25 * 0.5 * 0.25, 1e-12) );
	CHECK_THAT( value.imag(), WithinAbs(-3 * 0.75 * 0.5 * 0.75, 1e-12) );
}

TEST_CASE(
	"row_extraction_kernel should add the voxels on both sides of x = 0",
	"[row_extraction_kernel]"
)
{
	std::vector<complex_type> volume(cube_extent * cube_extent * cube_half);
	volume[index(0, 1, 0)] = complex_type(2, 1);
	volume[index(0, 7, 1)] = complex_type(6, 5);

	// Half of the voxel (0, 1, 0), with a negative sign, and half of the
	// conjugate of the voxel (1, -1, 0), with a positive one.
	const auto value = extract_at(volume, {{ -0.5, 1.0, 0.0 }});

	CHECK_THAT( value.real(), WithinAbs(-1.0 + 3.0, 1e-12) );
	CHECK_THAT( value.imag(), WithinAbs(-0.5 - 2.5, 1e-12) );
}

TEST_CASE(
	"row_extraction_kernel should read nothing beyond half the extent, and "
	"the same voxel at both ends of the y axis",
	"[row_extraction_kernel]"
)
{
	std::vector<complex_type> volume(cube_extent * cube_extent * cube_half);
	volume[index(0, 4, 1)] = complex_type(2, 0);
	volume[index(0, 3, 1)] = complex_type(100, 0);
	volume[index(0, 5, 1)] = complex_type(100, 0);

	// y = 4 and y = -4 are the same stored row. y = 5 and y = -5 are not
	// voxels of the volume, and do not wrap to the rows 5 and 3.
	const auto upper = extract_at(volume, {{ 1.0, 4.5, 0.0 }});
	const auto lower = extract_at(volume, {{ 1.0, -4.5, 0.0 }});

	CHECK_THAT( upper.real(), WithinAbs(-1.0, 1e-12) );
	CHECK_THAT( upper.imag(), WithinAbs(0.0, 1e-12) );
	CHECK_THAT( lower.real(), WithinAbs(-1.0, 1e-12) );
	CHECK_THAT( lower.imag(), WithinAbs(0.0, 1e-12) );
}

TEST_CASE(
	"row_extraction_kernel should read the same voxel at both ends of the x "
	"axis of an even extent",
	"[row_extraction_kernel]"
)
{
	std::vector<complex_type> volume(cube_extent * cube_extent * cube_half);
	volume[index(2, 1, 4)] = complex_type(2, 1);
	volume[index(6, 7, 4)] = complex_type(100, 100);

	// x = -4 is stored where x = 4 is, with a negative sign at y = 1 and
	// z = 2. It is not the conjugate of the voxel (4, -1, -2).
	const auto upper = extract_at(volume, {{ 3.75, 1.0, 2.0 }});
	const auto lower = extract_at(volume, {{ -3.75, 1.0, 2.0 }});

	CHECK_THAT( upper.real(), WithinAbs(-1.5, 1e-12) );
	CHECK_THAT( upper.imag(), WithinAbs(-0.75, 1e-12) );
	CHECK_THAT( lower.real(), WithinAbs(-1.5, 1e-12) );
	CHECK_THAT( lower.imag(), WithinAbs(-0.75, 1e-12) );
}

TEST_CASE(
	"row_extraction_kernel should multiply a sample by its radial weight "
	"and its phases, and write 0 where the weight is 0 or the shell lies "
	"beyond the last",
	"[row_extraction_kernel]"
)
{
	// Every voxel cancels its sign, so a sample inside the volume gathers
	// (1, 2).
	std::vector<complex_type> volume(cube_extent * cube_extent * cube_half);
	for (std::size_t z = 0; z < cube_extent; ++z)
	for (std::size_t y = 0; y < cube_extent; ++y)
	for (std::size_t x = 0; x < cube_half; ++x)
	{
		const auto sign = (x + y + z) % 2 == 0 ? 1.0 : -1.0;
		volume[index(z, y, x)] = sign * complex_type(1, 2);
	}
	const triangle_window window;
	const auto prepared = make_prepared_volume(volume, cube_extent, wide_guard);
	kernel_type kernel(window, prepared);

	// The samples are every other element of their array.
	std::vector<complex_type> samples(6, complex_type(-7, -7));
	const std::vector<complex_type> phases = {
		complex_type(0, 1), complex_type(1, 0), complex_type(1, 0)
	};
	const std::vector<double> radial = { 2.0, 0.0, 1.0 };
	kernel.extract(
		extraction_row<double>(
			0,
			{{ 1, 1, 1 }},
			{{ 0.5, 0, 0 }},
			samples.data(),
			2,
			phases.data(),
			complex_type(0, 1),
			radial.data(),
			1,
			1
		),
		0,
		3
	);

	// The two phases of the first sample multiply to -1.
	CHECK_THAT( samples[0].real(), WithinAbs(-2.0, 1e-12) );
	CHECK_THAT( samples[0].imag(), WithinAbs(-4.0, 1e-12) );
	CHECK( samples[2] == complex_type(0, 0) );
	CHECK( samples[4] == complex_type(0, 0) );
	CHECK( samples[1] == complex_type(-7, -7) );
	CHECK( samples[3] == complex_type(-7, -7) );
	CHECK( samples[5] == complex_type(-7, -7) );
}

TEST_CASE(
	"row_extraction_kernel should extract only the samples of its range",
	"[row_extraction_kernel]"
)
{
	const auto volume = make_half_spectrum(cube_extent, 3);
	const triangle_window window;
	const auto prepared = make_prepared_volume(volume, cube_extent, wide_guard);
	kernel_type kernel(window, prepared);

	std::vector<complex_type> samples(4, complex_type(-7, -7));
	const std::vector<complex_type> phases(4, complex_type(1, 0));
	const std::vector<double> radial(4, 1.0);
	const volume_frequency base = {{ 0.3, 0.6, -0.2 }};
	const volume_frequency step = {{ 0.7, 0.1, 0.4 }};
	kernel.extract(
		extraction_row<double>(
			0,
			base,
			step,
			samples.data(),
			1,
			phases.data(),
			complex_type(1, 0),
			radial.data(),
			1,
			3
		),
		1,
		3
	);

	CHECK( samples[0] == complex_type(-7, -7) );
	CHECK( samples[3] == complex_type(-7, -7) );
	for (std::size_t k = 1; k < 3; ++k)
	{
		const auto position = static_cast<double>(k);
		const auto expected = reference_trilinear_sample(
			volume,
			cube_extent,
			{{
				base[0] + position * step[0],
				base[1] + position * step[1],
				base[2] + position * step[2]
			}}
		);
		CHECK( std::abs(samples[k] - expected) <= 1e-12 );
	}
}

TEST_CASE(
	"row_extraction_kernel should sum over the full spectrum of a volume "
	"of an even extent",
	"[row_extraction_kernel]"
)
{
	check_row_against_reference(8, wide_guard);
}

TEST_CASE(
	"row_extraction_kernel should sum over the full spectrum of a volume "
	"of an odd extent",
	"[row_extraction_kernel]"
)
{
	check_row_against_reference(7, wide_guard);
}

TEST_CASE(
	"row_extraction_kernel should read each voxel of a sample whose window "
	"leaves the form, those beyond it as 0",
	"[row_extraction_kernel]"
)
{
	check_row_against_reference(8, 0);
	check_row_against_reference(7, 0);
	check_row_against_reference(8, 1);
}

TEST_CASE(
	"row_extraction_kernel should read each voxel of the samples of a chunk "
	"that leaves the form, and the others in place",
	"[row_extraction_kernel]"
)
{
	// With one guard plane, the form of 8 reaches |g| = 5. The first chunk
	// stays inside it, from x = -4.5 to 1.8; the second leaves it, up to
	// x = 5.4.
	const volume_frequency base = {{ -4.5, 1.3, -0.7 }};
	const volume_frequency step = {{ 0.1, 0.01, 0.02 }};
	check_row_against_reference(8, 1, base, step);
	check_row_against_reference(7, 1, base, step);
}

TEST_CASE(
	"row_extraction_kernel should read the voxel -N / 2 of an even N as the "
	"stored plane N / 2 also when the window leaves the form",
	"[row_extraction_kernel]"
)
{
	std::vector<complex_type> volume(cube_extent * cube_extent * cube_half);
	volume[index(2, 4, 4)] = complex_type(2, 1);
	volume[index(6, 4, 4)] = complex_type(100, 100);

	// With no guard plane, the mirror of the sample reaches y = -5, beyond
	// the form, so each voxel is read in turn. x = -4 is stored where x = 4
	// is, with a positive sign at y = 4 and z = 2. It is not the conjugate
	// of the voxel (4, -4, -2).
	const auto value = extract_at(volume, {{ -3.75, 4.0, 2.0 }}, 0);

	CHECK_THAT( value.real(), WithinAbs(1.5, 1e-12) );
	CHECK_THAT( value.imag(), WithinAbs(0.75, 1e-12) );
}
