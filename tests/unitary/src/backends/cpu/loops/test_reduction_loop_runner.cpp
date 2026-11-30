// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/loops/reduction_loop_runner.hpp>

#include <backends/cpu/loops/accumulator_buffers.hpp>
#include <backends/cpu/loops/indices/element_index_tags.hpp>
#include <backends/cpu/loops/reduction_element_adaptor.hpp>

#include <rexlib/core/layout/joint_layout.hpp>
#include <rexlib/core/layout/joint_layout_builder.hpp>
#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/span.hpp>

#include <array>
#include <cstddef>
#include <numeric>
#include <tuple>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;

namespace
{

// Sums integers.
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

using kernel_type = reduction_element_adaptor<sum_kernel>;
using stride_type = std::tuple<std::ptrdiff_t>;

// A layout whose axes are kept as given, the first one being the innermost.
joint_layout make_layout(
	const std::vector<std::size_t> &extents,
	const std::vector<std::vector<std::ptrdiff_t>> &strides
)
{
	joint_layout_builder builder;
	builder.set_extents(make_span(extents));
	for (const auto &operand : strides)
	{
		builder.add_operand(make_span(extents), make_span(operand), 0);
	}
	return builder.build({});
}

// Three rows of four consecutive integers, reduced along the rows into one
// output per row.
class row_sum_fixture
{
public:
	row_sum_fixture()
		: m_kept_layout(make_layout({ 3 }, { { 4 }, { 1 } }))
		, m_reduced_layout(make_layout({ 4 }, { { 1 } }))
		, m_kernel(make_reduction_element_adaptor(sum_kernel()))
	{
		std::iota(m_input.begin(), m_input.end(), 0);
	}

	auto make_runner()
	{
		return cpu::detail::make_reduction_runner(
			m_kernel,
			m_kept_layout,
			m_reduced_layout,
			4,
			std::tuple<int*>(m_output.data()),
			std::tuple<const int*>(m_input.data()),
			stride_type(4),
			stride_type(1),
			no_index_tag()
		);
	}

	const std::array<int, 3>& get_output() const noexcept
	{
		return m_output;
	}

private:
	joint_layout m_kept_layout;
	joint_layout m_reduced_layout;
	kernel_type m_kernel;
	std::array<int, 12> m_input{};
	std::array<int, 3> m_output{};
};

} // anonymous namespace

TEST_CASE_METHOD(
	row_sum_fixture,
	"reduction_loop_runner should reduce into every output of a range",
	"[reduction_loop_runner]"
)
{
	make_runner().reduce_range(0, 3);

	CHECK( get_output() == std::array<int, 3>{{ 6, 22, 38 }} );
}

TEST_CASE_METHOD(
	row_sum_fixture,
	"reduction_loop_runner should leave the outputs outside its range "
	"untouched",
	"[reduction_loop_runner]"
)
{
	make_runner().reduce_range(1, 2);

	CHECK( get_output() == std::array<int, 3>{{ 0, 22, 0 }} );
}

TEST_CASE_METHOD(
	row_sum_fixture,
	"reduction_loop_runner should fill between two runners what one fills",
	"[reduction_loop_runner]"
)
{
	make_runner().reduce_range(0, 1);
	make_runner().reduce_range(1, 3);

	CHECK( get_output() == std::array<int, 3>{{ 6, 22, 38 }} );
}

TEST_CASE_METHOD(
	row_sum_fixture,
	"reduction_loop_runner should merge the slices of the reduced space "
	"that chunks folded",
	"[reduction_loop_runner]"
)
{
	const std::size_t kept_count = 3;
	const std::size_t chunk_count = 2;
	decltype(make_runner())::partial_buffers buffers;
	cpu::detail::allocate_accumulator_buffers(buffers, chunk_count * kept_count);

	make_runner().fold_slice_into(0, kept_count, 0, 2, buffers);
	make_runner().fold_slice_into(1, kept_count, 2, 4, buffers);
	make_runner().merge_partials(chunk_count, kept_count, buffers);

	CHECK( get_output() == std::array<int, 3>{{ 6, 22, 38 }} );
}
