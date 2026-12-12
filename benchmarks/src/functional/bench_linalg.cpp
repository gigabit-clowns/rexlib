// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/benchmark/catch_benchmark.hpp>
#include <catch2/catch_test_macros.hpp>

#include <rexlib/functional/linalg.hpp>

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
#include <cstdint>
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

std::size_t count_of(const extent_list_type &extents)
{
	std::size_t result = 1;
	for (const auto extent : extents)
	{
		result *= extent;
	}
	return result;
}

/**
 * @brief An array of uniform random values in [-1, 1].
 */
template <typename T>
array make_random(
	const execution_context &context,
	const extent_list_type &extents,
	unsigned seed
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
	std::mt19937 engine(seed);
	std::uniform_real_distribution<double> unit(-1.0, 1.0);
	for (std::size_t i = 0; i < count_of(extents); ++i)
	{
		data[i] = static_cast<T>(unit(engine));
	}
	return result;
}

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
 * @brief Benchmark vecdot of one element type along the last axis, along
 * the first and against a vector broadcast along the batch.
 */
template <typename T>
void benchmark_vecdot(const execution_context &context, const char *name)
{
	struct contraction
	{
		extent_list_type left;
		extent_list_type right;
		std::ptrdiff_t axis = 0;
	};
	const std::vector<contraction> contractions = {
		{ { 4096, 256 }, { 4096, 256 }, -1 },
		{ { 256, 4096 }, { 256, 4096 }, 0 },
		{ { 4096, 256 }, { 256 }, -1 }
	};
	for (const auto &shapes : contractions)
	{
		const auto description = describe(shapes.left).substr(1) + " by" +
			describe(shapes.right) + " axis " + std::to_string(shapes.axis);
		// A section each, so that one contraction runs on its own.
		SECTION(description)
		{
			const auto left = make_random<T>(context, shapes.left, 73);
			const auto right = make_random<T>(context, shapes.right, 74);
			auto result = vecdot(left, right, shapes.axis, context);

			BENCHMARK(std::string("vecdot ") + name + " " + description)
			{
				return vecdot(left, right, shapes.axis, context, &result);
			};
		}
	}
}

} // anonymous namespace

TEST_CASE(
	"matrix products of many small, some medium and one large matrix",
	"[linalg]"
)
{
	const cpu_context context;
	const std::vector<extent_list_type> shapes = {
		{ 1024, 8, 8 },
		{ 64, 128, 128 },
		{ 512, 512 }
	};
	for (const auto &shape : shapes)
	{
		const auto left = make_random<double>(context.get(), shape, 71);
		const auto right = make_random<double>(context.get(), shape, 72);
		auto result = matmul(left, right, context.get());

		BENCHMARK("matmul" + describe(shape))
		{
			return matmul(left, right, context.get(), &result);
		};
	}
}

TEST_CASE(
	"vector dot products along the last axis, the first and against a "
	"broadcast vector",
	"[linalg]"
)
{
	const cpu_context context;
	SECTION("float32")
	{
		benchmark_vecdot<float>(context.get(), "float32");
	}
	SECTION("float64")
	{
		benchmark_vecdot<double>(context.get(), "float64");
	}
	SECTION("complex64")
	{
		benchmark_vecdot<std::complex<float>>(context.get(), "complex64");
	}
	SECTION("int32")
	{
		benchmark_vecdot<std::int32_t>(context.get(), "int32");
	}
}
