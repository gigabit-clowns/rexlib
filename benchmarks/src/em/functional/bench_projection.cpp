// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/benchmark/catch_benchmark.hpp>
#include <catch2/catch_test_macros.hpp>

#include <rexlib/em/functional/projection.hpp>

#include <rexlib/core/dispatch/dispatcher.hpp>
#include <rexlib/core/dispatch/execution_context.hpp>
#include <rexlib/core/dispatch/program_service.hpp>
#include <rexlib/core/hardware/buffer.hpp>
#include <rexlib/core/hardware/device_context.hpp>
#include <rexlib/core/hardware/device_index.hpp>
#include <rexlib/core/hardware/device_service.hpp>
#include <rexlib/core/hardware/memory_resource_affinity.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/ndarray/array_descriptor.hpp>
#include <rexlib/core/numerical/numerical_type_traits.hpp>
#include <rexlib/core/service_catalog.hpp>
#include <rexlib/em/ops/parameters/gridding_window.hpp>
#include <rexlib/functional/creation.hpp>

#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <random>
#include <sstream>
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

/**
 * @brief A random half spectrum of a volume of an extent.
 */
array make_volume(const execution_context &context, std::size_t extent)
{
	std::mt19937 engine(61);
	std::uniform_real_distribution<float> unit(-1.0F, 1.0F);
	std::vector<std::complex<float>> values(
		extent * extent * (extent / 2 + 1)
	);
	for (auto &value : values)
	{
		value = std::complex<float>(unit(engine), unit(engine));
	}
	return make_array(
		context, { extent, extent, extent / 2 + 1 }, values
	);
}

/**
 * @brief Transforms with uniformly drawn rotations and no translation.
 */
array make_transforms(const execution_context &context, std::size_t batch)
{
	std::mt19937 engine(67);
	std::normal_distribution<double> normal;
	std::vector<float> transforms;
	for (std::size_t b = 0; b < batch; ++b)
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
			transforms.push_back(static_cast<float>(value));
		}
	}
	return make_array(context, { batch, 3, 4 }, transforms);
}

/**
 * @brief Benchmark the extraction of a batch of slices of extent n from a
 * volume padded twice, into the same output.
 */
void benchmark_extraction(
	const execution_context &context,
	const array &volume,
	std::size_t n,
	std::size_t batch,
	const em::gridding_window &window
)
{
	const auto h = n / 2 + 1;
	const auto transforms = make_transforms(context, batch);
	const auto radial =
		make_array(context, { h }, std::vector<float>(h, 1.0F));
	auto slices =
		em::extract_slices(volume, transforms, radial, n, window, context);

	std::ostringstream name;
	name << "extract_slices, n = " << n << ", N = " << 2 * n
		<< ", B = " << batch << ", " << window.get_profile();
	BENCHMARK(name.str())
	{
		return em::extract_slices(
			volume, transforms, radial, n, window, context, &slices
		);
	};
}

/**
 * @brief One section per extraction of the grid, each extracting once.
 */
void extract_grid_once(const execution_context &context)
{
	const std::size_t batch = 64;
	for (const std::size_t n : { 64u, 128u })
	{
		for (const auto &window : {
			em::gridding_window::linear(),
			em::gridding_window::kaiser_bessel(2.0, 9.0)
		})
		{
			DYNAMIC_SECTION(
				"extract_slices, n = " << n << ", N = " << 2 * n
				<< ", B = " << batch << ", " << window.get_profile()
			)
			{
				const auto h = n / 2 + 1;
				const auto volume = make_volume(context, 2 * n);
				const auto transforms = make_transforms(context, batch);
				const auto radial = make_array(
					context, { h }, std::vector<float>(h, 1.0F)
				);
				em::extract_slices(
					volume, transforms, radial, n, window, context
				);
			}
		}
	}
}

} // anonymous namespace

TEST_CASE(
	"slice extraction over the typical sizes, from a volume padded twice",
	"[projection]"
)
{
	const cpu_context context;
	for (const std::size_t n : { 64u, 128u, 256u })
	{
		const auto volume = make_volume(context.get(), 2 * n);
		for (const std::size_t batch : { 64u, 256u })
		{
			for (const auto &window : {
				em::gridding_window::linear(),
				em::gridding_window::kaiser_bessel(2.0, 9.0)
			})
			{
				benchmark_extraction(context.get(), volume, n, batch, window);
			}
		}
	}
}

TEST_CASE(
	"slice extraction of one slice, its rows spread over the threads",
	"[projection]"
)
{
	const cpu_context context;
	const std::size_t n = 256;
	const auto volume = make_volume(context.get(), 2 * n);
	benchmark_extraction(
		context.get(), volume, n, 1, em::gridding_window::linear()
	);
}

TEST_CASE(
	"slice extraction of a fixed amount of work, one call per section",
	"[.slice_extraction_fixed_work]"
)
{
	// One extraction per section, which -c selects.
	const cpu_context context;
	extract_grid_once(context.get());
}
