// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/benchmark/catch_benchmark.hpp>
#include <catch2/catch_test_macros.hpp>

#include <rexlib/em/functional/spectrum.hpp>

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
#include <rexlib/functional/creation.hpp>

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

std::string describe(const extent_list_type &extents)
{
	std::ostringstream oss;
	for (std::size_t i = 0; i < extents.size(); ++i)
	{
		oss << (i ? "x" : " ") << extents[i];
	}
	return oss.str();
}

/**
 * @brief An array of real values drawn uniformly from an interval.
 */
template <typename T>
array make_uniform(
	const execution_context &context,
	const extent_list_type &extents,
	float low,
	float high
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
	std::size_t count = 1;
	for (const auto extent : extents)
	{
		count *= extent;
	}

	auto *data = static_cast<T*>(result.get_storage()->get_host_ptr());
	std::mt19937 engine(83);
	std::uniform_real_distribution<float> distribution(low, high);
	for (std::size_t i = 0; i < count; ++i)
	{
		data[i] = T(distribution(engine));
	}
	return result;
}

} // anonymous namespace

TEST_CASE(
	"Translation of a stack of particles, each by its shift, and of a "
	"particle by many shifts",
	"[spectrum]"
)
{
	const cpu_context context;

	for (const auto &shape : std::vector<extent_list_type>{
		{ 4096, 128 },
		{ 256, 512 }
	})
	{
		const auto count = shape[0];
		const auto n = shape[1];
		const auto spectra = make_uniform<std::complex<float>>(
			context.get(), { count, n, n / 2 + 1 }, -1.0F, 1.0F
		);
		const auto shifts =
			make_uniform<float>(context.get(), { count, 2 }, -8.0F, 8.0F);
		auto result =
			em::translate_half_spectrum_2d(spectra, shifts, context.get());

		BENCHMARK("translate_half_spectrum_2d" + describe(shape))
		{
			return em::translate_half_spectrum_2d(
				spectra,
				shifts,
				context.get(),
				&result
			);
		};
	}

	const std::size_t n = 128;
	const auto spectrum = make_uniform<std::complex<float>>(
		context.get(), { n, n / 2 + 1 }, -1.0F, 1.0F
	);
	const auto shifts =
		make_uniform<float>(context.get(), { 4096, 2 }, -8.0F, 8.0F);
	auto result =
		em::translate_half_spectrum_2d(spectrum, shifts, context.get());
	BENCHMARK("translate_half_spectrum_2d 1x128 by 4096 shifts")
	{
		return em::translate_half_spectrum_2d(
			spectrum,
			shifts,
			context.get(),
			&result
		);
	};
}

TEST_CASE(
	"Resizing of a stack of half spectra and of one large half spectrum to "
	"other extents",
	"[spectrum]"
)
{
	const cpu_context context;

	// The spectra of each case: how many, their extent and the extent they
	// are resized to.
	for (const auto &shape : std::vector<extent_list_type>{
		{ 256, 256, 64 },
		{ 256, 64, 256 },
		{ 256, 256, 256 },
		{ 1, 4096, 1024 },
		{ 1, 1024, 4096 }
	})
	{
		const auto count = shape[0];
		const auto n = shape[1];
		const auto extent = shape[2];
		const auto spectra = make_uniform<std::complex<float>>(
			context.get(), { count, n, n / 2 + 1 }, -1.0F, 1.0F
		);
		auto result =
			em::resize_half_spectrum_2d(spectra, extent, context.get());

		BENCHMARK(
			"resize_half_spectrum_2d" + describe({ count, n }) + " to " +
			std::to_string(extent)
		)
		{
			return em::resize_half_spectrum_2d(
				spectra,
				extent,
				context.get(),
				&result
			);
		};
	}
}
