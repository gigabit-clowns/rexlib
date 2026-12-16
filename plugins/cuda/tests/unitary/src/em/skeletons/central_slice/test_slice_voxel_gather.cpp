// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <em/skeletons/central_slice/slice_voxel_gather.hpp>

#include <rexlib/backends/portable/em/parameters/gridding_window/box_window.hpp>
#include <rexlib/backends/portable/em/parameters/gridding_window/kaiser_bessel_window.hpp> // editorconfig-checker-disable-line
#include <rexlib/backends/portable/em/parameters/gridding_window/triangle_window.hpp> // editorconfig-checker-disable-line
#include <rexlib/backends/portable/em/programs/projection/slice_frame.hpp>
#include <rexlib/backends/portable/em/programs/projection/slice_shell.hpp>
#include <rexlib/em/parameters/gridding_window/kaiser_bessel_table.hpp>
#include <rexlib/em/parameters/gridding_window/make_kaiser_bessel_table.hpp>

#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>
#include <map>
#include <random>
#include <string>
#include <tuple>
#include <vector>

using namespace rexlib;
using namespace rexlib::cuda;

namespace
{

using voxel_key = std::tuple<std::int32_t, std::int32_t, std::int32_t>;

/**
 * @brief The sums of the terms of a voxel.
 */
template <typename T>
struct voxel_sums
{
	T real = T(0);
	T imaginary = T(0);
	T denominator = T(0);
	bool touched = false;
};

/**
 * @brief Whether two values have the same bits.
 */
template <typename T>
bool same_bits(T a, T b)
{
	return std::memcmp(&a, &b, sizeof(T)) == 0;
}

/**
 * @brief The frequency of a stored row.
 */
std::int32_t row_frequency(std::int32_t row, std::int32_t n)
{
	return row < (n + 1) / 2 ? row : row - n;
}

/**
 * @brief A prepared slice with random values, and the frame it lands by.
 */
template <typename T>
class prepared_case
{
public:
	prepared_case(
		const portable::slice_frame &frame,
		std::int32_t n,
		unsigned seed,
		bool every_shell
	)
		: m_frame(frame)
		, m_n(n)
	{
		const auto h = n / 2 + 1;
		std::mt19937 engine(seed);
		std::uniform_real_distribution<double> value(-1.0, 1.0);
		const auto count = static_cast<std::size_t>(n * h);
		m_values.resize(2 * count);
		m_weights.resize(count);
		for (std::size_t i = 0; i < count; ++i)
		{
			m_values[2 * i] = static_cast<T>(value(engine));
			m_values[2 * i + 1] = static_cast<T>(value(engine));
			m_weights[i] = static_cast<T>(value(engine));
		}
		// Every shell, or every other one.
		for (std::int32_t shell = 0; shell < h; ++shell)
		{
			m_shells.push_back(every_shell || shell % 2 == 0 ? 1 : 0);
		}
		const auto &y = frame.get_y_step();
		for (std::int32_t row = 0; row < n; ++row)
		{
			const auto k_y = static_cast<double>(row_frequency(row, n));
			for (int d = 0; d < 3; ++d)
			{
				m_row_bases.push_back(static_cast<T>(k_y * y[d]));
			}
		}
	}

	prepared_slice_view<T> get_view() const
	{
		return prepared_slice_view<T>{
			m_values.data(),
			m_weights.data(),
			m_row_bases.data(),
			m_shells.data(),
			m_n
		};
	}

	/**
	 * @brief Scatter every sample of the full spectrum onto the voxels its
	 * window places it on, as the CPU does, in the order of k_y then k_x.
	 */
	template <typename Window>
	std::map<voxel_key, voxel_sums<T>> scatter(const Window &window) const
	{
		std::map<voxel_key, voxel_sums<T>> result;
		const auto n = m_n;
		const auto h = n / 2 + 1;
		const auto limit = n / 2;
		const auto taps = window.get_tap_count();
		const auto &x = m_frame.get_x_step();
		const T step[3] = {
			static_cast<T>(x[0]), static_cast<T>(x[1]), static_cast<T>(x[2])
		};
		for (auto k_y = -limit; k_y <= limit; ++k_y)
		{
			const auto row = k_y < 0 ? k_y + n : k_y;
			for (auto k_x = -limit; k_x <= limit; ++k_x)
			{
				const auto shell = portable::get_slice_shell(n, k_x, k_y);
				if (shell < 0 || m_shells[shell] == 0)
				{
					continue;
				}
				std::int32_t first[3];
				T position[3];
				for (int d = 0; d < 3; ++d)
				{
					position[d] = unfused_placement()(
						m_row_bases[3 * row + d], static_cast<T>(k_x), step[d]
					);
					first[d] = window.get_first_voxel(position[d]);
				}
				const auto element = k_x >= 0
					? static_cast<std::size_t>(row * h + k_x)
					: static_cast<std::size_t>(
						(k_y > 0 ? n - k_y : -k_y) * h - k_x
					);
				const auto sign = k_x >= 0 ? T(1) : T(-1);
				for (std::int32_t a = 0; a < taps; ++a)
				{
					for (std::int32_t b = 0; b < taps; ++b)
					{
						for (std::int32_t c = 0; c < taps; ++c)
						{
							const std::int32_t tap[3] = { a, b, c };
							T kappa = T(1);
							for (int d = 0; d < 3; ++d)
							{
								kappa *= window.get_weight(
									first[d], tap[d], position[d]
								);
							}
							auto &sums = result[voxel_key(
								first[0] + a, first[1] + b, first[2] + c
							)];
							sums.real += kappa * m_values[2 * element];
							sums.imaginary +=
								kappa * (sign * m_values[2 * element + 1]);
							sums.denominator += kappa * m_weights[element];
							sums.touched = true;
						}
					}
				}
			}
		}
		return result;
	}

private:
	portable::slice_frame m_frame;
	std::int32_t m_n;
	std::vector<T> m_values;
	std::vector<T> m_weights;
	std::vector<T> m_row_bases;
	std::vector<std::uint8_t> m_shells;
};

/**
 * @brief A window of each kind, with the table a Kaiser-Bessel one reads.
 */
template <typename T>
class window_case
{
public:
	explicit window_case(double half_width)
		: m_table(em::make_kaiser_bessel_table(half_width, 9.0))
	{
		for (const auto value : m_table.get_values())
		{
			m_values.push_back(static_cast<T>(value));
		}
	}

	portable::kaiser_bessel_window<T> get_window() const
	{
		return portable::kaiser_bessel_window<T>(
			m_values.data(),
			m_table.get_step_count(),
			static_cast<T>(m_table.get_scale()),
			static_cast<T>(m_table.get_half_width()),
			m_table.get_tap_count()
		);
	}

	double get_reach() const
	{
		return static_cast<double>(m_table.get_tap_count()) -
			m_table.get_half_width();
	}

private:
	em::kaiser_bessel_table m_table;
	std::vector<T> m_values;
};

/**
 * @brief Compare the gather at every voxel of [-N / 2 - 1, N / 2 + 1]^3
 * with a scatter, bit for bit, and check that the boxes of single voxels
 * that receive a term meet the slice.
 *
 * @return std::size_t The number of voxels that received a term there.
 */
template <typename T, typename Window>
std::size_t check_against_scatter(
	const prepared_case<T> &slice,
	const portable::slice_frame &frame,
	std::int32_t n,
	std::int32_t big,
	const Window &window,
	double window_reach
)
{
	const auto geometry =
		make_slice_insertion_geometry<T>(frame, n, big, window_reach);
	REQUIRE( geometry.active == 1 );
	const auto expected = slice.scatter(window);
	const auto bound = big / 2 + 1;
	std::size_t reached = 0;
	for (auto g_z = -bound; g_z <= bound; ++g_z)
	{
		for (auto g_y = -bound; g_y <= bound; ++g_y)
		{
			for (auto g_x = -bound; g_x <= bound; ++g_x)
			{
				voxel_sums<T> actual;
				gather_slice_voxel(
					geometry,
					slice.get_view(),
					window,
					unfused_placement(),
					g_x,
					g_y,
					g_z,
					actual.real,
					actual.imaginary,
					actual.denominator
				);
				const auto found = expected.find(voxel_key(g_x, g_y, g_z));
				const auto reference = found == expected.end()
					? voxel_sums<T>()
					: found->second;
				INFO( "g = " << g_x << ", " << g_y << ", " << g_z );
				CHECK( same_bits(actual.real, reference.real) );
				CHECK( same_bits(actual.imaginary, reference.imaginary) );
				CHECK( same_bits(actual.denominator, reference.denominator) );
				if (reference.touched)
				{
					++reached;
					const std::int32_t voxel[3] = { g_x, g_y, g_z };
					CHECK( slice_meets_box(geometry, voxel, voxel) );
				}
			}
		}
	}
	return reached;
}

/**
 * @brief Run the comparison with every window.
 */
template <typename T>
void check_every_window(
	const portable::slice_frame &frame,
	std::int32_t n,
	std::int32_t big,
	unsigned seed
)
{
	const prepared_case<T> slice(frame, n, seed, seed % 2 == 0);

	SECTION( "box" )
	{
		check_against_scatter(
			slice, frame, n, big, portable::box_window(), 0.5
		);
	}
	SECTION( "triangle" )
	{
		check_against_scatter(
			slice, frame, n, big, portable::triangle_window(), 1.0
		);
	}
	SECTION( "kaiser_bessel" )
	{
		const auto half_width = GENERATE(1.5, 2.0, 2.25, 4.0);
		const window_case<T> window(half_width);
		INFO( "half-width " << half_width );
		check_against_scatter(
			slice, frame, n, big, window.get_window(), window.get_reach()
		);
	}
}

/**
 * @brief A frame from its rows, scaled by N / n.
 */
portable::slice_frame make_frame(
	std::array<double, 3> x_row,
	std::array<double, 3> y_row,
	std::int32_t n,
	std::int32_t big
)
{
	return portable::slice_frame(
		x_row,
		y_row,
		static_cast<double>(big) / static_cast<double>(n)
	);
}

/**
 * @brief The rows of a random rotation.
 */
std::array<std::array<double, 3>, 2> random_rows(unsigned seed)
{
	std::mt19937 engine(seed);
	std::normal_distribution<double> normal;
	std::array<double, 3> a{{ normal(engine), normal(engine), normal(engine) }};
	std::array<double, 3> b{{ normal(engine), normal(engine), normal(engine) }};
	const auto length = [](const std::array<double, 3> &v)
	{
		return std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
	};
	const auto la = length(a);
	for (auto &value : a)
	{
		value /= la;
	}
	const auto dot = a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
	for (int d = 0; d < 3; ++d)
	{
		b[d] -= dot * a[d];
	}
	const auto lb = length(b);
	for (auto &value : b)
	{
		value /= lb;
	}
	return {{ a, b }};
}

} // anonymous namespace

TEMPLATE_TEST_CASE(
	"gather_slice_voxel should add to a voxel the terms a scatter adds, in "
	"its order, for random rotations",
	"[slice_voxel_gather]",
	float,
	double
)
{
	const auto extents = GENERATE(
		std::make_pair(8, 12),
		std::make_pair(7, 9),
		std::make_pair(8, 8),
		std::make_pair(9, 9)
	);
	const auto seed = GENERATE(1u, 2u, 3u);
	const auto rows = random_rows(seed);
	INFO( "n = " << extents.first << ", N = " << extents.second );

	check_every_window<TestType>(
		make_frame(rows[0], rows[1], extents.first, extents.second),
		extents.first,
		extents.second,
		seed
	);
}

TEMPLATE_TEST_CASE(
	"gather_slice_voxel should add to a voxel the terms a scatter adds for "
	"frames whose steps are 0 along some axes",
	"[slice_voxel_gather]",
	float,
	double
)
{
	// The identity, a rotation by 90 degrees about z and a tilt about x.
	const auto frame_index = GENERATE(0, 1, 2);
	const std::array<std::array<double, 3>, 2> rows[3] = {
		{{ {{ 1, 0, 0 }}, {{ 0, 1, 0 }} }},
		{{ {{ 0, 1, 0 }}, {{ -1, 0, 0 }} }},
		{{ {{ 1, 0, 0 }}, {{ 0, 0.6, 0.8 }} }}
	};
	const auto extents =
		GENERATE(std::make_pair(8, 12), std::make_pair(7, 7));
	INFO( "frame " << frame_index );

	check_every_window<TestType>(
		make_frame(
			rows[frame_index][0], rows[frame_index][1],
			extents.first, extents.second
		),
		extents.first,
		extents.second,
		static_cast<unsigned>(10 + frame_index)
	);
}

TEMPLATE_TEST_CASE(
	"gather_slice_voxel should add to a voxel the terms a scatter adds for "
	"degenerate, near-singular and scaled frames",
	"[slice_voxel_gather]",
	float,
	double
)
{
	const auto frame_index = GENERATE(0, 1, 2, 3, 4);
	const std::array<std::array<double, 3>, 2> rows[5] = {
		// Rank 1: the rows are parallel.
		{{ {{ 0.6, 0.8, 0 }}, {{ -0.3, -0.4, 0 }} }},
		// Rank 0: both rows are 0.
		{{ {{ 0, 0, 0 }}, {{ 0, 0, 0 }} }},
		// Near-singular and not orthonormal.
		{{ {{ 0.6, 0.8, 0 }}, {{ 0.6, 0.8, 1e-5 }} }},
		// Scaled up, so that most samples land far beyond N / 2.
		{{ {{ 3.1, 0.2, -0.7 }}, {{ 0.4, -2.9, 1.3 }} }},
		// Scaled down, onto a few voxels.
		{{ {{ 0.01, 0.02, 0 }}, {{ 0, 0.015, 0.01 }} }}
	};
	const auto extents =
		GENERATE(std::make_pair(8, 12), std::make_pair(7, 9));
	INFO( "frame " << frame_index );

	check_every_window<TestType>(
		make_frame(
			rows[frame_index][0], rows[frame_index][1],
			extents.first, extents.second
		),
		extents.first,
		extents.second,
		static_cast<unsigned>(20 + frame_index)
	);
}

TEMPLATE_TEST_CASE(
	"gather_slice_voxel should add to a voxel the terms a scatter adds for "
	"the smallest extents",
	"[slice_voxel_gather]",
	float,
	double
)
{
	const auto n = GENERATE(1, 2, 3, 4, 5);
	const auto big = GENERATE(1, 2, 3, 4, 5);
	const auto rows = random_rows(static_cast<unsigned>(30 + n * 7 + big));
	INFO( "n = " << n << ", N = " << big );

	check_every_window<TestType>(
		make_frame(rows[0], rows[1], n, big),
		n,
		big,
		static_cast<unsigned>(n + big)
	);
}

TEMPLATE_TEST_CASE(
	"make_slice_insertion_geometry should make a frame that is not finite "
	"inactive",
	"[slice_voxel_gather]",
	float,
	double
)
{
	const auto bad = GENERATE(
		std::numeric_limits<double>::quiet_NaN(),
		std::numeric_limits<double>::infinity()
	);
	const portable::slice_frame frame({{ 1, bad, 0 }}, {{ 0, 1, 0 }}, 1.0);

	const auto geometry = make_slice_insertion_geometry<TestType>(
		frame, 8, 8, 1.0
	);

	CHECK( geometry.active == 0 );
	const std::int32_t low[3] = { -4, -4, -4 };
	const std::int32_t high[3] = { 4, 4, 4 };
	CHECK_FALSE( slice_meets_box(geometry, low, high) );
}
