// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/benchmark/catch_benchmark.hpp>
#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/em/skeletons/central_slice/slice_insertion_functor.hpp>

#include <backends/cpu/em/programs/reconstruction/insert_slices/unit_weight.hpp>
#include <backends/cpu/hardware/functor_program.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_insertion_layout_plan.hpp> // editorconfig-checker-disable-line

#include <rexlib/backends/cpu/hardware/thread_pool.hpp>
#include <rexlib/core/meta/type_list.hpp>

// editorconfig-checker-disable-next-line
#include <backends/cpu/em/skeletons/central_slice/fixtures/slice_insertion_cases.hpp> // editorconfig-checker-disable-line

#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <random>
#include <sstream>
#include <string>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;
using namespace rexlib::test;

namespace
{

/**
 * @brief Draw a uniformly distributed rotation for every transform, without
 * translation.
 */
void draw_rotations(std::vector<float> &transforms)
{
	std::mt19937 engine(42);
	std::normal_distribution<double> normal;
	for (std::size_t first = 0; first < transforms.size(); first += 12)
	{
		double w = normal(engine);
		double x = normal(engine);
		double y = normal(engine);
		double z = normal(engine);
		const auto norm = std::sqrt(w * w + x * x + y * y + z * z);
		w /= norm;
		x /= norm;
		y /= norm;
		z /= norm;
		const std::array<double, 12> rows = {{
			1 - 2 * (y * y + z * z), 2 * (x * y - w * z),
			2 * (x * z + w * y), 0,
			2 * (x * y + w * z), 1 - 2 * (x * x + z * z),
			2 * (y * z - w * x), 0,
			2 * (x * z - w * y), 2 * (y * z + w * x),
			1 - 2 * (x * x + y * y), 0
		}};
		for (std::size_t i = 0; i < rows.size(); ++i)
		{
			transforms[first + i] = static_cast<float>(rows[i]);
		}
	}
}

/**
 * @brief Random slices of 256 pixels under uniformly drawn rotations, 128
 * per call into a volume of 512, in float32.
 */
insertion_case<float> make_case()
{
	const std::size_t n = 256;
	const std::size_t big = 512;
	const std::size_t batch = 128;
	const auto h = n / 2 + 1;
	insertion_case<float> data(
		insertion_variant::plain,
		case_extents(
			{ big, big, big / 2 + 1 },
			{ batch, n, h },
			{ batch, 3, 4 },
			{ h },
			{ batch, n, h }
		),
		41
	);
	draw_rotations(data.get_transforms());
	return data;
}

/**
 * @brief Random images of 64 pixels, each at every one of some uniformly
 * drawn rotations, into a volume of 128, in float32.
 */
insertion_case<float> make_table_case(
	std::size_t image_count,
	std::size_t transform_count
)
{
	const std::size_t n = 64;
	const std::size_t big = 128;
	const auto h = n / 2 + 1;
	insertion_case<float> data(
		insertion_variant::plain,
		case_extents(
			{ big, big, big / 2 + 1 },
			{ image_count, 1, n, h },
			{ transform_count, 3, 4 },
			{ h },
			{}
		),
		43
	);
	draw_rotations(data.get_transforms());
	return data;
}

/**
 * @brief Benchmark the insertion of a case under a tuning, in place.
 */
void benchmark_tuning(
	const std::string &name,
	const insertion_case<float> &data,
	const em::gridding_window &window,
	const slice_insertion_tuning &tuning
)
{
	thread_pool pool(thread_pool::get_default_worker_count());
	const insertion_operands<float> operands(data, true);
	const std::vector<std::size_t> ranks = { 3, 3, 2, 2, 1, 0, 1 };
	const std::array<std::size_t, 2> shift_inputs = {{
		unit_weight::shift_index, unit_weight::weight_index
	}};
	slice_insertion_layout_plan plan(
		make_span(operands.get_output_descriptors()),
		make_span(operands.get_input_descriptors()),
		make_span(ranks),
		unit_weight::transform_index,
		make_span(shift_inputs)
	);
	const auto program = make_functor_program(
		slice_insertion_functor<float, unit_weight>(
			std::move(plan),
			window,
			unit_weight::parameters_type(),
			tuning
		),
		type_list<std::complex<float>, float>(),
		type_list<
			std::complex<float>,
			float,
			std::complex<float>,
			float,
			float,
			float,
			float
		>()
	);

	BENCHMARK(name.c_str())
	{
		operands.run(*program, pool);
	};
}

} // anonymous namespace

TEST_CASE(
	"slice insertion over the size and the number of the tiles",
	"[slice_insertion_tuning]"
)
{
	const auto data = make_case();
	const auto window = em::gridding_window::linear();
	for (const std::size_t budget : { 1u << 20, 1u << 22, 1u << 24 })
	{
		for (const std::size_t per_thread : { 4u, 8u, 16u })
		{
			std::ostringstream name;
			name << budget / 1024 << " KiB, " << per_thread
				<< " per thread, n = 256, N = 512, B = 128";
			benchmark_tuning(
				name.str(),
				data,
				window,
				slice_insertion_tuning(
					budget,
					per_thread,
					slice_insertion_tuning().get_sum_byte_budget()
				)
			);
		}
	}
}

TEST_CASE(
	"slice insertion of images that share their transforms",
	"[slice_insertion_sums]"
)
{
	const auto window = em::gridding_window::linear();
	for (const std::size_t image_count : { 1u, 32u })
	{
		std::ostringstream name;
		name << image_count
			<< " images at 256 transforms, n = 64, N = 128";
		benchmark_tuning(
			name.str(),
			make_table_case(image_count, 256),
			window,
			slice_insertion_tuning()
		);
	}
}

TEST_CASE(
	"slice insertion of many images at few transforms",
	"[slice_insertion_sums]"
)
{
	const auto window = em::gridding_window::linear();
	for (const std::size_t image_count : { 256u, 4096u })
	{
		for (const std::size_t transform_count : { 1u, 2u, 4u, 8u, 16u })
		{
			std::ostringstream name;
			name << image_count << " images at " << transform_count
				<< " transforms, n = 64, N = 128";
			benchmark_tuning(
				name.str(),
				make_table_case(image_count, transform_count),
				window,
				slice_insertion_tuning()
			);
		}
	}
}
