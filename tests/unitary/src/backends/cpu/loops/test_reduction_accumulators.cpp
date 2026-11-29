// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/loops/reduction_accumulators.hpp>

#include <backends/cpu/loops/accumulator_buffers.hpp>
#include <backends/cpu/loops/indices/element_index_tags.hpp>
#include <backends/cpu/loops/reduction_element_adaptor.hpp>

#include <rexlib/core/meta/type_list.hpp>

#include <array>
#include <cstddef>
#include <numeric>
#include <stdexcept>
#include <tuple>

using namespace rexlib;
using namespace rexlib::cpu;

namespace
{

// Sums integers, and has no answer for a reduction over none.
struct sum_kernel
{
	template <typename Outputs, typename Inputs>
	struct accumulators
	{
		using type = type_list<int>;
	};

	void seed(int &accumulator, const int *value) const noexcept
	{
		accumulator = *value;
	}

	void combine(int &accumulator, const int *value) const noexcept
	{
		accumulator += *value;
	}

	void merge(int &accumulator, const int &other) const noexcept
	{
		accumulator += other;
	}

	void finalize(
		int *result,
		const int &accumulator,
		std::size_t
	) const noexcept
	{
		*result = accumulator;
	}
};

// As sum_kernel, with zero for a reduction over no elements.
struct sum_kernel_with_identity
	: sum_kernel
{
	void identity(int &accumulator) const noexcept
	{
		accumulator = 0;
	}
};

template <typename Kernel>
using accumulators_of = cpu::detail::reduction_accumulators<
	reduction_element_adaptor<Kernel>,
	std::tuple<int*>,
	std::tuple<const int*>,
	std::tuple<std::ptrdiff_t>,
	std::tuple<std::ptrdiff_t>
>;

// Three rows of four consecutive integers, one row per output.
std::array<int, 12> make_input()
{
	std::array<int, 12> input{};
	std::iota(input.begin(), input.end(), 0);
	return input;
}

const std::size_t strip_width = 3;
const std::size_t row_length = 4;

template <typename Kernel>
accumulators_of<Kernel> make_accumulators(
	const reduction_element_adaptor<Kernel> &kernel
)
{
	return accumulators_of<Kernel>(
		kernel,
		std::tuple<std::ptrdiff_t>(4),
		std::tuple<std::ptrdiff_t>(1),
		{{ 1 }},
		row_length
	);
}

} // anonymous namespace

TEST_CASE(
	"reduction_accumulators should fold a strip from its seed to its outputs",
	"[reduction_accumulators]"
)
{
	const auto input = make_input();
	std::array<int, 3> output{};
	const auto kernel = make_reduction_element_adaptor(sum_kernel());
	auto accumulators = make_accumulators(kernel);
	const std::tuple<const int*> first(input.data());
	const std::tuple<const int*> second(input.data() + 1);

	accumulators.seed(first, strip_width, no_index_tag());
	accumulators.combine(second, strip_width, row_length - 1, no_index_tag());
	accumulators.finalize(std::tuple<int*>(output.data()), strip_width);

	CHECK( output == std::array<int, 3>{{ 6, 22, 38 }} );
}

TEST_CASE(
	"reduction_accumulators should merge the partials every chunk saved",
	"[reduction_accumulators]"
)
{
	const auto input = make_input();
	std::array<int, 3> output{};
	const auto kernel = make_reduction_element_adaptor(sum_kernel());
	accumulators_of<sum_kernel>::partial_buffers buffers;
	cpu::detail::allocate_accumulator_buffers(buffers, 2 * strip_width);

	// The first chunk folds the first two elements of every row, and the
	// second chunk the last two.
	for (std::size_t chunk = 0; chunk < 2; ++chunk)
	{
		auto accumulators = make_accumulators(kernel);
		const std::tuple<const int*> first(input.data() + 2 * chunk);
		const std::tuple<const int*> second(input.data() + 2 * chunk + 1);
		accumulators.seed(first, strip_width, no_index_tag());
		accumulators.combine(second, strip_width, 1, no_index_tag());
		accumulators.save(buffers, chunk * strip_width, strip_width);
	}

	auto accumulators = make_accumulators(kernel);
	accumulators.merge_all(buffers, 0, strip_width, 2, strip_width);
	accumulators.finalize(std::tuple<int*>(output.data()), strip_width);

	CHECK( output == std::array<int, 3>{{ 6, 22, 38 }} );
}

TEST_CASE(
	"reduction_accumulators should start from the identity of a kernel that "
	"has one",
	"[reduction_accumulators]"
)
{
	std::array<int, 3> output = {{ 7, 7, 7 }};
	const auto kernel =
		make_reduction_element_adaptor(sum_kernel_with_identity());
	auto accumulators = make_accumulators(kernel);

	accumulators.set_identity(strip_width);
	accumulators.finalize(std::tuple<int*>(output.data()), strip_width);

	CHECK( output == std::array<int, 3>{{ 0, 0, 0 }} );
}

TEST_CASE(
	"reduction_accumulators should reject the identity of a kernel without "
	"one",
	"[reduction_accumulators]"
)
{
	const auto kernel = make_reduction_element_adaptor(sum_kernel());
	auto accumulators = make_accumulators(kernel);

	CHECK_THROWS_AS(
		accumulators.set_identity(strip_width),
		std::invalid_argument
	);
}

TEST_CASE(
	"reduction_accumulators should prefer a run of at least one element",
	"[reduction_accumulators]"
)
{
	CHECK( accumulators_of<sum_kernel>::preferred_run_length(1) > 0 );
	CHECK( accumulators_of<sum_kernel>::preferred_run_length(strip_width) > 0 );
}
