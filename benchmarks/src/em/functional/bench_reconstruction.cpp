// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/benchmark/catch_benchmark.hpp>
#include <catch2/catch_test_macros.hpp>

#include <rexlib/em/functional/reconstruction.hpp>

#include <rexlib/core/dispatch/dispatcher.hpp>
#include <rexlib/core/dispatch/execution_context.hpp>
#include <rexlib/core/dispatch/program_service.hpp>
#include <rexlib/core/hardware/device_context.hpp>
#include <rexlib/core/hardware/device_index.hpp>
#include <rexlib/core/hardware/buffer.hpp>
#include <rexlib/core/hardware/device_service.hpp>
#include <rexlib/core/hardware/memory_resource_affinity.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/ndarray/array_descriptor.hpp>
#include <rexlib/core/numerical/numerical_type_traits.hpp>
#include <rexlib/core/service_catalog.hpp>
#include <rexlib/functional/creation.hpp>

#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <random>
#include <sstream>
#include <string>
#include <vector>

using namespace rexlib;

namespace
{

using extent_list_type = std::vector<std::size_t>;

/**
 * @brief An execution context on the CPU.
 */
class cpu_context
{
public:
	cpu_context()
	{
		const auto devices = m_catalog.get_service<device_service>();
		const auto programs = m_catalog.get_service<program_service>();
		const auto session =
			devices->create_device_session(device_index("cpu", 0));
		m_context = execution_context(
			device_context(session),
			make_eager_dispatcher(programs)
		);
	}

	const execution_context& get() const noexcept
	{
		return m_context;
	}

private:
	service_catalog m_catalog;
	execution_context m_context;
};

template <typename T>
array make_array(
	const execution_context &context,
	const extent_list_type &extents,
	const std::vector<T> &values
)
{
	auto result = empty(
		array_descriptor(
			strided_layout::make_contiguous_layout(make_span(extents)),
			numerical_type_of<T>::value
		),
		memory_resource_affinity::device,
		context
	);
	auto *data = static_cast<T*>(result.get_storage()->get_host_ptr());
	for (std::size_t i = 0; i < values.size(); ++i)
	{
		data[i] = values[i];
	}
	return result;
}

array make_zeros(
	const execution_context &context,
	const extent_list_type &extents,
	numerical_type data_type
)
{
	return zeros(
		array_descriptor(
			strided_layout::make_contiguous_layout(make_span(extents)),
			data_type
		),
		memory_resource_affinity::device,
		context
	);
}

/**
 * @brief Draw uniformly distributed rotations as transforms without
 * translation.
 *
 * @return std::vector<T> The twelve elements of each transform.
 */
template <typename T>
std::vector<T> draw_transforms(std::mt19937 &engine, std::size_t count)
{
	std::normal_distribution<double> normal;
	std::vector<T> result;
	result.reserve(12 * count);
	for (std::size_t transform = 0; transform < count; ++transform)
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
		for (const auto value : rows)
		{
			result.push_back(static_cast<T>(value));
		}
	}
	return result;
}

/**
 * @brief The operands of an insertion: random slices under uniformly drawn
 * rotations, a zero shift, unit weights and radial weights, and the
 * accumulators.
 *
 * @tparam T The real type of the operands.
 */
template <typename T>
class insertion_operands
{
public:
	insertion_operands(
		const execution_context &context,
		std::size_t slice_extent,
		std::size_t volume_extent,
		std::size_t batch
	)
		: m_description(describe(slice_extent, volume_extent, batch))
	{
		const auto n = slice_extent;
		const auto h = n / 2 + 1;
		const extent_list_type volume = {
			volume_extent, volume_extent, volume_extent / 2 + 1
		};

		std::mt19937 engine(51);
		std::uniform_real_distribution<T> unit(T(-1), T(1));

		std::vector<std::complex<T>> slices(batch * n * h);
		for (auto &value : slices)
		{
			value = std::complex<T>(unit(engine), unit(engine));
		}
		std::vector<T> spectrum_weights(batch * n * h);
		for (auto &value : spectrum_weights)
		{
			value = T(0.5) * (unit(engine) + T(1));
		}
		const auto transforms = draw_transforms<T>(engine, batch);
		std::vector<T> ctf;
		for (std::size_t b = 0; b < batch; ++b)
		{
			ctf.insert(ctf.end(), { T(15000), T(14000), T(0.5), T(0) });
		}

		m_numerator = make_zeros(
			context, volume, numerical_type_of<std::complex<T>>::value
		);
		m_denominator =
			make_zeros(context, volume, numerical_type_of<T>::value);
		m_slices = make_array(context, { batch, n, h }, slices);
		m_spectrum_weights =
			make_array(context, { batch, n, h }, spectrum_weights);
		m_transforms = make_array(context, { batch, 3, 4 }, transforms);
		m_shifts = make_array(context, { 2 }, std::vector<T>(2, T(0)));
		m_weights = make_array(context, {}, std::vector<T>(1, T(1)));
		m_ctf = make_array(context, { batch, 4 }, ctf);
		m_radial = make_array(context, { h }, std::vector<T>(h, T(1)));
	}

	const std::string& get_description() const noexcept
	{
		return m_description;
	}

	array& get_numerator() noexcept { return m_numerator; }
	array& get_denominator() noexcept { return m_denominator; }
	const array& get_slices() const noexcept { return m_slices; }
	const array& get_spectrum_weights() const noexcept
	{
		return m_spectrum_weights;
	}
	const array& get_transforms() const noexcept { return m_transforms; }
	const array& get_shifts() const noexcept { return m_shifts; }
	const array& get_weights() const noexcept { return m_weights; }
	const array& get_ctf() const noexcept { return m_ctf; }
	const array& get_radial() const noexcept { return m_radial; }

private:
	static std::string describe(
		std::size_t slice_extent,
		std::size_t volume_extent,
		std::size_t batch
	)
	{
		std::ostringstream oss;
		oss << "n = " << slice_extent << ", N = " << volume_extent
			<< ", B = " << batch << ", "
			<< numerical_type_of<T>::value;
		return oss.str();
	}

	std::string m_description;
	array m_numerator;
	array m_denominator;
	array m_slices;
	array m_spectrum_weights;
	array m_transforms;
	array m_shifts;
	array m_weights;
	array m_ctf;
	array m_radial;
};

/**
 * @brief Benchmark the three insertions over operands, in place.
 */
template <typename T>
void benchmark_insertions(
	const execution_context &context,
	insertion_operands<T> &operands,
	const em::gridding_window &window,
	bool every_operation
)
{
	std::ostringstream suffix;
	suffix << ", " << operands.get_description() << ", "
		<< window.get_profile();

	BENCHMARK("insert_slices" + suffix.str())
	{
		return em::insert_slices(
			operands.get_numerator(),
			operands.get_denominator(),
			operands.get_slices(),
			operands.get_transforms(),
			operands.get_shifts(),
			operands.get_weights(),
			operands.get_radial(),
			window,
			context,
			&operands.get_numerator(),
			&operands.get_denominator()
		);
	};

	if (!every_operation)
	{
		return;
	}

	BENCHMARK("insert_weighted_slices" + suffix.str())
	{
		return em::insert_weighted_slices(
			operands.get_numerator(),
			operands.get_denominator(),
			operands.get_slices(),
			operands.get_spectrum_weights(),
			operands.get_transforms(),
			operands.get_shifts(),
			operands.get_weights(),
			operands.get_radial(),
			window,
			context,
			&operands.get_numerator(),
			&operands.get_denominator()
		);
	};

	BENCHMARK("insert_ctf_slices" + suffix.str())
	{
		return em::insert_ctf_slices(
			operands.get_numerator(),
			operands.get_denominator(),
			operands.get_slices(),
			operands.get_transforms(),
			operands.get_shifts(),
			operands.get_ctf(),
			operands.get_weights(),
			operands.get_radial(),
			window,
			em::ctf_optics(300, 2.7, 0.1),
			1.0,
			context,
			&operands.get_numerator(),
			&operands.get_denominator()
		);
	};
}

/**
 * @brief The operands of an insertion of a table of hypotheses: random
 * images, each at every one of some uniformly drawn rotations and under
 * every one of some shifts, a weight per hypothesis, unit radial weights
 * and the accumulators.
 *
 * @tparam T The real type of the operands.
 */
template <typename T>
class hypothesis_operands
{
public:
	/**
	 * @param live_fraction The fraction of the weights that are 1. The
	 * others are 0.
	 */
	hypothesis_operands(
		const execution_context &context,
		std::size_t slice_extent,
		std::size_t volume_extent,
		std::size_t image_count,
		std::size_t transform_count,
		std::size_t shift_count,
		double live_fraction
	)
	{
		const auto n = slice_extent;
		const auto h = n / 2 + 1;
		const extent_list_type volume = {
			volume_extent, volume_extent, volume_extent / 2 + 1
		};

		std::mt19937 engine(53);
		std::uniform_real_distribution<T> unit(T(-1), T(1));
		std::bernoulli_distribution is_live(live_fraction);

		std::vector<std::complex<T>> images(image_count * n * h);
		for (auto &value : images)
		{
			value = std::complex<T>(unit(engine), unit(engine));
		}
		const auto transforms = draw_transforms<T>(engine, transform_count);
		std::vector<T> shifts(shift_count * 2);
		for (auto &value : shifts)
		{
			value = T(3) * unit(engine);
		}
		std::vector<T> weights(image_count * transform_count * shift_count);
		for (auto &value : weights)
		{
			value = is_live(engine) ? T(1) : T(0);
		}
		std::vector<T> ctf;
		for (std::size_t image = 0; image < image_count; ++image)
		{
			ctf.insert(ctf.end(), { T(15000), T(14000), T(0.5), T(0) });
		}

		m_numerator = make_zeros(
			context, volume, numerical_type_of<std::complex<T>>::value
		);
		m_denominator =
			make_zeros(context, volume, numerical_type_of<T>::value);
		m_images = make_array(context, { image_count, 1, 1, n, h }, images);
		m_transforms =
			make_array(context, { transform_count, 1, 3, 4 }, transforms);
		m_shifts = make_array(context, { shift_count, 2 }, shifts);
		m_weights = make_array(
			context, { image_count, transform_count, shift_count }, weights
		);
		m_ctf = make_array(context, { image_count, 1, 1, 4 }, ctf);
		m_radial = make_array(context, { h }, std::vector<T>(h, T(1)));

		std::ostringstream oss;
		oss << image_count << " images, " << transform_count
			<< " transforms, " << shift_count << " shifts, "
			<< 100.0 * live_fraction << "% of the weights not 0, n = "
			<< slice_extent << ", N = " << volume_extent << ", "
			<< numerical_type_of<T>::value;
		m_description = oss.str();
	}

	const std::string& get_description() const noexcept
	{
		return m_description;
	}

	array& get_numerator() noexcept { return m_numerator; }
	array& get_denominator() noexcept { return m_denominator; }
	const array& get_images() const noexcept { return m_images; }
	const array& get_transforms() const noexcept { return m_transforms; }
	const array& get_shifts() const noexcept { return m_shifts; }
	const array& get_weights() const noexcept { return m_weights; }
	const array& get_ctf() const noexcept { return m_ctf; }
	const array& get_radial() const noexcept { return m_radial; }

private:
	std::string m_description;
	array m_numerator;
	array m_denominator;
	array m_images;
	array m_transforms;
	array m_shifts;
	array m_weights;
	array m_ctf;
	array m_radial;
};

/**
 * @brief Benchmark the plain and the CTF insertion of a table of
 * hypotheses, in place.
 */
template <typename T>
void benchmark_hypotheses(
	const execution_context &context,
	hypothesis_operands<T> &operands
)
{
	const auto window = em::gridding_window::linear();

	BENCHMARK("insert_slices, " + operands.get_description())
	{
		return em::insert_slices(
			operands.get_numerator(),
			operands.get_denominator(),
			operands.get_images(),
			operands.get_transforms(),
			operands.get_shifts(),
			operands.get_weights(),
			operands.get_radial(),
			window,
			context,
			&operands.get_numerator(),
			&operands.get_denominator()
		);
	};

	BENCHMARK("insert_ctf_slices, " + operands.get_description())
	{
		return em::insert_ctf_slices(
			operands.get_numerator(),
			operands.get_denominator(),
			operands.get_images(),
			operands.get_transforms(),
			operands.get_shifts(),
			operands.get_ctf(),
			operands.get_weights(),
			operands.get_radial(),
			window,
			em::ctf_optics(300, 2.7, 0.1),
			1.0,
			context,
			&operands.get_numerator(),
			&operands.get_denominator()
		);
	};
}

} // anonymous namespace

TEST_CASE(
	"slice insertion of a table of hypotheses, padded twice",
	"[reconstruction][hypotheses]"
)
{
	const cpu_context context;
	for (const double live_fraction : { 1.0, 0.05 })
	{
		hypothesis_operands<float> operands(
			context.get(), 64, 128, 32, 256, 16, live_fraction
		);
		benchmark_hypotheses(context.get(), operands);
	}
}

TEST_CASE(
	"slice insertion over the typical sizes, padded twice",
	"[reconstruction]"
)
{
	const cpu_context context;
	for (const std::size_t n : { 64u, 128u, 256u })
	{
		for (const std::size_t batch : { 64u, 256u })
		{
			insertion_operands<float> operands(
				context.get(), n, 2 * n, batch
			);
			for (const auto &window : {
				em::gridding_window::linear(),
				em::gridding_window::kaiser_bessel(2.0, 9.0)
			})
			{
				benchmark_insertions(
					context.get(),
					operands,
					window,
					n == 256 && batch == 64
				);
			}
		}
	}
}

TEST_CASE(
	"slice insertion of 512-pixel images, padded twice",
	"[reconstruction][.large]"
)
{
	// The accumulators take 6.5 GB.
	const cpu_context context;
	insertion_operands<float> operands(context.get(), 512, 1024, 64);
	benchmark_insertions(
		context.get(),
		operands,
		em::gridding_window::linear(),
		false
	);
}

namespace
{

/**
 * @brief Insert operands once, in place, through the plain or the CTF
 * insertion.
 */
template <typename T>
void insert_once(
	const execution_context &context,
	insertion_operands<T> &operands,
	const em::gridding_window &window,
	bool ctf
)
{
	if (ctf)
	{
		em::insert_ctf_slices(
			operands.get_numerator(),
			operands.get_denominator(),
			operands.get_slices(),
			operands.get_transforms(),
			operands.get_shifts(),
			operands.get_ctf(),
			operands.get_weights(),
			operands.get_radial(),
			window,
			em::ctf_optics(300, 2.7, 0.1),
			1.0,
			context,
			&operands.get_numerator(),
			&operands.get_denominator()
		);
		return;
	}

	em::insert_slices(
		operands.get_numerator(),
		operands.get_denominator(),
		operands.get_slices(),
		operands.get_transforms(),
		operands.get_shifts(),
		operands.get_weights(),
		operands.get_radial(),
		window,
		context,
		&operands.get_numerator(),
		&operands.get_denominator()
	);
}

/**
 * @brief One section per insertion of the grid, each inserting once.
 */
template <typename T>
void insert_grid_once(const execution_context &context)
{
	for (const std::size_t n : { 64u, 128u, 256u })
	{
		for (const std::size_t batch : { 64u, 256u })
		{
			for (const auto &window : {
				em::gridding_window::nearest(),
				em::gridding_window::linear(),
				em::gridding_window::kaiser_bessel(2.0, 9.0)
			})
			{
				for (const bool ctf : { false, true })
				{
					DYNAMIC_SECTION(
						(ctf ? "insert_ctf_slices" : "insert_slices")
						<< ", n = " << n << ", B = " << batch << ", "
						<< window.get_profile() << ", "
						<< numerical_type_of<T>::value
					)
					{
						insertion_operands<T> operands(
							context, n, 2 * n, batch
						);
						insert_once(context, operands, window, ctf);
					}
				}
			}
		}
	}
}

} // anonymous namespace

TEST_CASE(
	"slice insertion of a fixed amount of work, one call per section",
	"[.slice_insertion_fixed_work]"
)
{
	// One insertion per section, which -c selects.
	const cpu_context context;
	insert_grid_once<float>(context.get());
	insert_grid_once<double>(context.get());
}
