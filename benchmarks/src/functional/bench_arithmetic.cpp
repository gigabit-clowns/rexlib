// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/benchmark/catch_benchmark.hpp>
#include <catch2/catch_test_macros.hpp>

#include <rexlib/functional/arithmetic.hpp>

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
#include <rexlib/core/span.hpp>
#include <rexlib/functional/creation.hpp>

#include <complex>
#include <cstddef>
#include <cstdint>
#include <random>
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

/**
 * @brief Convert a drawn magnitude and sign into an element.
 *
 * @tparam T The element type.
 * @param magnitude The magnitude, at least one.
 * @param negative Whether the element is negative.
 * @param tag Selects the element type.
 * @return T The element, never zero.
 */
template <typename T>
T make_element(double magnitude, bool negative, const T* /*tag*/)
{
	return static_cast<T>(negative ? -magnitude : magnitude);
}

template <typename T>
std::complex<T> make_element(
	double magnitude,
	bool negative,
	const std::complex<T>* /*tag*/
)
{
	return std::complex<T>(
		static_cast<T>(magnitude),
		static_cast<T>(negative ? -magnitude : magnitude)
	);
}

/**
 * @brief A square image of a million elements of either sign, none zero.
 */
template <typename T>
array make_operand(const execution_context &context, unsigned seed)
{
	const extent_list_type extents = { 1024, 1024 };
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
	std::uniform_real_distribution<double> magnitude(1.0, 100.0);
	std::bernoulli_distribution negative(0.5);
	const T *tag = nullptr;
	for (std::size_t i = 0; i < extents[0] * extents[1]; ++i)
	{
		const auto drawn = magnitude(engine);
		data[i] = make_element(drawn, negative(engine), tag);
	}
	return result;
}

std::string describe(const char *verb, const char *type)
{
	return std::string(verb) + ", " + type + ", 1024x1024";
}

/**
 * @brief Benchmark add and abs over a million elements.
 */
template <typename T>
void benchmark_add_and_abs(const char *type)
{
	const cpu_context context;
	const auto x = make_operand<T>(context.get(), 29);
	const auto y = make_operand<T>(context.get(), 31);

	auto sum = add(x, y, context.get());
	BENCHMARK(describe("add", type))
	{
		return add(x, y, context.get(), &sum);
	};

	auto magnitude = abs(x, context.get());
	BENCHMARK(describe("abs", type))
	{
		return abs(x, context.get(), &magnitude);
	};
}

/**
 * @brief Benchmark divmod over a million elements.
 */
template <typename T>
void benchmark_divmod(const char *type)
{
	const cpu_context context;
	const auto x = make_operand<T>(context.get(), 37);
	const auto y = make_operand<T>(context.get(), 41);

	auto results = divmod(x, y, context.get());
	BENCHMARK(describe("divmod", type))
	{
		return divmod(
			x,
			y,
			context.get(),
			&results.first,
			&results.second
		);
	};
}

} // anonymous namespace

TEST_CASE(
	"add and abs of a million elements",
	"[arithmetic][add][abs]"
)
{
	benchmark_add_and_abs<std::int32_t>("int32");
	benchmark_add_and_abs<float>("float32");
	benchmark_add_and_abs<std::complex<float>>("complex_float32");
}

TEST_CASE(
	"divmod of a million elements",
	"[arithmetic][divmod]"
)
{
	benchmark_divmod<std::int32_t>("int32");
	benchmark_divmod<float>("float32");
}
