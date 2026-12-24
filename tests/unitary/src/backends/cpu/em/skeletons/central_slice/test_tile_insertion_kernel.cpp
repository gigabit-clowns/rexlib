// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <backends/cpu/em/skeletons/central_slice/tile_insertion_kernel.hpp>

#include <backends/cpu/em/parameters/gridding_window/box_window.hpp>
#include <backends/cpu/em/parameters/gridding_window/triangle_window.hpp>
#include <backends/cpu/em/programs/reconstruction/insert_slices/unit_weight.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/em/skeletons/central_slice/alternating_sign.hpp>
#include <backends/cpu/em/skeletons/central_slice/row_insertion_kernel.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_entry.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_frame.hpp>
#include <backends/cpu/em/skeletons/central_slice/tabulated_phase.hpp>
#include <backends/cpu/em/skeletons/central_slice/volume_tile.hpp>
#include <backends/cpu/skeletons/fourier/axis_phase.hpp>

#include <core/layout/operand_core.hpp>

#include <rexlib/em/ops/parameters/gridding_window.hpp>

#include "fixtures/slice_insertion_cases.hpp"

#include <complex>
#include <cstddef>
#include <cstring>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;
using namespace rexlib::test;

namespace
{

using complex_type = std::complex<double>;

/**
 * @brief One slice of extent n to insert into a volume of extent big under
 * a weight, with what a tile kernel takes of it.
 */
class tile_case
{
public:
	tile_case(std::size_t n, std::size_t big, double weight, unsigned seed)
		: m_data(
			insertion_variant::plain,
			case_extents(
				{ big, big, big / 2 + 1 },
				{ 1, n, n / 2 + 1 },
				{ 1, 3, 4 },
				{ 1, n / 2 + 1 },
				{}
			),
			seed
		)
		, m_phases(n / 2 + 1 + n)
	{
		m_data.get_weights()[0] = weight;
		const auto h = n / 2 + 1;
		const auto &transform = m_data.get_transforms();
		const auto centre = static_cast<double>(n / 2);
		const auto sincos =
			resolve_run_function<double>(sincos_elementary_function());
		fill_axis_phase(sincos, m_phases.data(), h, n, centre + transform[3]);
		fill_axis_phase(
			sincos,
			m_phases.data() + h,
			n,
			n,
			centre + transform[7]
		);
	}

	const insertion_case<double>& get_data() const { return m_data; }

	const complex_type* get_phases() const { return m_phases.data(); }

	/**
	 * @brief The entry of the slice, with a last shell.
	 */
	slice_entry make_entry(std::ptrdiff_t last_shell) const
	{
		const auto &transform = m_data.get_transforms();
		return slice_entry(
			slice_frame(
				{{ transform[0], transform[1], transform[2] }},
				{{ transform[4], transform[5], transform[6] }},
				static_cast<double>(m_data.get_volume_extent()) /
					static_cast<double>(m_data.get_slice_extent())
			),
			last_shell,
			m_data.get_weights()[0],
			0,
			0,
			0
		);
	}

	operand_core get_volume_core() const
	{
		const auto big = m_data.get_volume_extent();
		const auto half = big / 2 + 1;
		return operand_core(
			3,
			{{ big, big, half }},
			{{ static_cast<std::ptrdiff_t>(big * half),
				static_cast<std::ptrdiff_t>(half),
				1 }}
		);
	}

	operand_core get_slice_core() const
	{
		const auto n = m_data.get_slice_extent();
		const auto h = n / 2 + 1;
		return operand_core(
			2, {{ n, h, 1 }}, {{ static_cast<std::ptrdiff_t>(h), 1, 0 }}
		);
	}

	operand_core get_radial_core() const
	{
		const auto h = m_data.get_slice_extent() / 2 + 1;
		return operand_core(1, {{ h, 1, 1 }}, {{ 1, 0, 0 }});
	}

private:
	insertion_case<double> m_data;
	std::vector<complex_type> m_phases;
};

/**
 * @brief Insert the slice of a case into its accumulators, tile by tile.
 *
 * @param z_cuts The stored indices along z at which a tile ends and the
 * next one starts.
 */
template <typename VolumePhase>
insertion_result<double> insert_by_tiles(
	const tile_case &single,
	const VolumePhase &volume_phase,
	const std::vector<std::size_t> &z_cuts
)
{
	using kernel_type = tile_insertion_kernel<
		double, triangle_window, VolumePhase, unit_weight
	>;
	const auto &data = single.get_data();
	const auto big = data.get_volume_extent();
	const auto h = data.get_slice_extent() / 2 + 1;
	const triangle_window window;
	kernel_type kernel(
		typename kernel_type::row_kernel_type(
			window,
			volume_phase,
			big,
			single.get_volume_core(),
			single.get_volume_core()
		),
		data.get_slice_extent(),
		single.get_slice_core(),
		single.get_radial_core()
	);

	auto numerator = data.get_numerator();
	auto denominator = data.get_denominator();
	std::size_t z_begin = 0;
	for (const auto z_end : z_cuts)
	{
		kernel.set_tile(
			numerator.data(),
			denominator.data(),
			volume_tile(big, z_begin, z_end, 0, big)
		);
		kernel.insert(
			single.make_entry(static_cast<std::ptrdiff_t>(h) - 1),
			unit_weight::slice_state<double>(),
			data.get_slices().data(),
			data.get_radial().data(),
			single.get_phases()
		);
		z_begin = z_end;
	}
	return insertion_result<double>(numerator, denominator);
}

/**
 * @brief Insert, in complex64 and with the box window, a slice of ones
 * whose rows step along z by y_step and whose samples step along z by
 * x_tilt, into a volume of the slice's extent, tile by tile.
 *
 * @param z_cuts As insert_by_tiles takes them.
 * @return std::vector<float> The numerator's components, then the
 * denominator.
 */
std::vector<float> insert_ones_by_tiles(
	double y_step,
	double x_tilt,
	const std::vector<std::size_t> &z_cuts
)
{
	using kernel_type = tile_insertion_kernel<
		float, box_window, alternating_sign<float>, unit_weight
	>;
	const std::size_t n = 12;
	const auto h = n / 2 + 1;
	const operand_core volume_core(
		3,
		{{ n, n, h }},
		{{ static_cast<std::ptrdiff_t>(n * h),
			static_cast<std::ptrdiff_t>(h),
			1 }}
	);
	const box_window window;
	const alternating_sign<float> volume_phase;
	kernel_type kernel(
		kernel_type::row_kernel_type(
			window, volume_phase, n, volume_core, volume_core
		),
		n,
		operand_core(
			2, {{ n, h, 1 }}, {{ static_cast<std::ptrdiff_t>(h), 1, 0 }}
		),
		operand_core(1, {{ h, 1, 1 }}, {{ 1, 0, 0 }})
	);
	const std::vector<std::complex<float>> slice(n * h, 1.0f);
	const std::vector<float> radial(h, 1.0f);
	const std::vector<std::complex<float>> phases(h + n, 1.0f);
	const slice_entry entry(
		slice_frame({{ 1, 0, x_tilt }}, {{ 0, 0, y_step }}, 1.0),
		static_cast<std::ptrdiff_t>(h) - 1,
		1.0,
		0,
		0,
		0
	);

	std::vector<std::complex<float>> numerator(n * n * h);
	std::vector<float> denominator(n * n * h);
	std::size_t z_begin = 0;
	for (const auto z_end : z_cuts)
	{
		kernel.set_tile(
			numerator.data(),
			denominator.data(),
			volume_tile(n, z_begin, z_end, 0, n)
		);
		kernel.insert(
			entry,
			unit_weight::slice_state<float>(),
			slice.data(),
			radial.data(),
			phases.data()
		);
		z_begin = z_end;
	}

	std::vector<float> result;
	for (const auto &value : numerator)
	{
		result.push_back(value.real());
		result.push_back(value.imag());
	}
	result.insert(result.end(), denominator.begin(), denominator.end());
	return result;
}

/**
 * @brief Whether two sequences of floats have the same bits.
 */
bool same_bits(const std::vector<float> &a, const std::vector<float> &b)
{
	return a.size() == b.size() &&
		std::memcmp(a.data(), b.data(), a.size() * sizeof(float)) == 0;
}

} // anonymous namespace

TEST_CASE(
	"tile_insertion_kernel should insert a slice into a tile that spans "
	"the volume as the contract states",
	"[tile_insertion_kernel]"
)
{
	SECTION( "an even volume" )
	{
		const tile_case single(6, 12, 1.0, 31);

		const auto result =
			insert_by_tiles(single, alternating_sign<double>(), { 12 });

		check_close(
			result,
			reference(single.get_data(), em::gridding_window::linear()),
			1e-9
		);
	}

	SECTION( "an odd volume" )
	{
		const tile_case single(5, 7, 1.0, 32);

		const auto result =
			insert_by_tiles(single, tabulated_phase<double>(7), { 7 });

		check_close(
			result,
			reference(single.get_data(), em::gridding_window::linear()),
			1e-9
		);
	}
}

TEST_CASE(
	"tile_insertion_kernel should scale a slice by its weight",
	"[tile_insertion_kernel]"
)
{
	const tile_case single(6, 12, -1.5, 35);

	const auto result =
		insert_by_tiles(single, alternating_sign<double>(), { 12 });

	check_close(
		result,
		reference(single.get_data(), em::gridding_window::linear()),
		1e-9
	);
}

TEST_CASE(
	"tile_insertion_kernel should give the tiles of a volume the bits of "
	"one tile that spans it",
	"[tile_insertion_kernel]"
)
{
	const tile_case single(6, 12, 1.0, 33);
	const alternating_sign<double> volume_phase;

	const auto whole = insert_by_tiles(single, volume_phase, { 12 });
	const auto tiled = insert_by_tiles(single, volume_phase, { 3, 7, 12 });

	CHECK( identical(tiled, whole) );
}

TEST_CASE(
	"tile_insertion_kernel should neither read nor add a slice without a "
	"shell to insert or whose weight is 0",
	"[tile_insertion_kernel]"
)
{
	using kernel_type = tile_insertion_kernel<
		double, triangle_window, alternating_sign<double>, unit_weight
	>;
	// The last shell and the weight of the slice.
	const auto last_shell = GENERATE(std::ptrdiff_t(-1), std::ptrdiff_t(3));
	const tile_case single(6, 12, last_shell < 0 ? 1.0 : 0.0, 34);
	const auto &data = single.get_data();
	const triangle_window window;
	const alternating_sign<double> volume_phase;
	kernel_type kernel(
		kernel_type::row_kernel_type(
			window,
			volume_phase,
			12,
			single.get_volume_core(),
			single.get_volume_core()
		),
		6,
		single.get_slice_core(),
		single.get_radial_core()
	);
	auto numerator = data.get_numerator();
	auto denominator = data.get_denominator();
	kernel.set_tile(
		numerator.data(), denominator.data(), volume_tile(12, 0, 12, 0, 12)
	);

	kernel.insert(
		single.make_entry(last_shell),
		unit_weight::slice_state<double>(),
		nullptr,
		nullptr,
		nullptr
	);

	CHECK( numerator == data.get_numerator() );
	CHECK( denominator == data.get_denominator() );
}

TEST_CASE(
	"tile_insertion_kernel should place a sample whose frequency rounds "
	"onto the next tile in that tile",
	"[tile_insertion_kernel]"
)
{
	// The row k_y = 1 lies at z = 2.5 - 1e-9, which rounds to 2.5 in
	// float. The box window places 2.5 on the voxel 3, in the second tile,
	// whose reach starts at 2.5. The rows either do not move along z or
	// move by far less than a rounding of float.
	const auto y_step = GENERATE(2.5 - 1e-9, 2.5);
	const auto x_tilt = GENERATE(0.0, 1e-12);

	const auto whole = insert_ones_by_tiles(y_step, x_tilt, { 12 });
	const auto tiled = insert_ones_by_tiles(y_step, x_tilt, { 3, 12 });

	CHECK( same_bits(tiled, whole) );
	// The sample (0, 1), alone on the voxel z = 3, y = 0, x = 0.
	CHECK( tiled[2 * 12 * 12 * 7 + 3 * 12 * 7] == 1.0f );
}
