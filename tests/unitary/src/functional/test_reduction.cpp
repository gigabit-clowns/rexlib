// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/functional/reduction.hpp>

#include <rexlib/ops/reduction/all_operation.hpp>
#include <rexlib/ops/reduction/amax_operation.hpp>
#include <rexlib/ops/reduction/amin_operation.hpp>
#include <rexlib/ops/reduction/any_operation.hpp>
#include <rexlib/ops/reduction/argmax_operation.hpp>
#include <rexlib/ops/reduction/argmin_operation.hpp>
#include <rexlib/ops/reduction/count_nonzero_operation.hpp>
#include <rexlib/ops/reduction/cumulative_sum_operation.hpp>
#include <rexlib/ops/reduction/logsumexp_operation.hpp>
#include <rexlib/ops/reduction/mean_operation.hpp>
#include <rexlib/ops/reduction/product_operation.hpp>
#include <rexlib/ops/reduction/sum_operation.hpp>

#include "fixtures/verb_dispatch_fixture.hpp"

#include <cstddef>
#include <stdexcept>
#include <vector>

using namespace rexlib;
using namespace rexlib::ops;
using rexlib::test::verb_dispatch_fixture;
using trompeloeil::_;

namespace
{

/**
 * @brief Whether @p op is a sum_operation that keeps its reduced axes.
 */
bool keeps_dimensions(const operation &op)
{
	const auto *sum = dynamic_cast<const sum_operation*>(&op);
	return sum && sum->get_parameters().get_keep_dimensions();
}

} // anonymous namespace

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"sum dispatches a sum_operation carrying the resolved axes",
	"[array_reduction]"
)
{
	check_reduction_verb<sum_operation>(sum, sum);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"product dispatches a product_operation carrying the resolved axes",
	"[array_reduction]"
)
{
	check_reduction_verb<product_operation>(product, product);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"amin dispatches a amin_operation carrying the resolved axes",
	"[array_reduction]"
)
{
	check_reduction_verb<amin_operation>(amin, amin);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"amax dispatches a amax_operation carrying the resolved axes",
	"[array_reduction]"
)
{
	check_reduction_verb<amax_operation>(amax, amax);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"all dispatches a all_operation carrying the resolved axes",
	"[array_reduction]"
)
{
	check_reduction_verb<all_operation>(all, all);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"any dispatches a any_operation carrying the resolved axes",
	"[array_reduction]"
)
{
	check_reduction_verb<any_operation>(any, any);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"argmin dispatches a argmin_operation carrying the resolved axes",
	"[array_reduction]"
)
{
	check_reduction_verb<argmin_operation>(argmin, argmin);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"argmax dispatches a argmax_operation carrying the resolved axes",
	"[array_reduction]"
)
{
	check_reduction_verb<argmax_operation>(argmax, argmax);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"count_nonzero dispatches a count_nonzero_operation carrying the "
	"resolved axes",
	"[array_reduction]"
)
{
	check_reduction_verb<count_nonzero_operation>(count_nonzero, count_nonzero);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"mean dispatches a mean_operation carrying the resolved axes",
	"[array_reduction]"
)
{
	check_reduction_verb<mean_operation>(mean, mean);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"logsumexp dispatches a logsumexp_operation carrying the resolved axes",
	"[array_reduction]"
)
{
	check_reduction_verb<logsumexp_operation>(logsumexp, logsumexp);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"a reduction rejects an axis that names none",
	"[array_reduction]"
)
{
	// The rank is known here, so an axis outside it is caught before an
	// operation is ever built.
	std::shared_ptr<mock_buffer> x_storage;
	const array x_array = make_operand(x_storage);
	const const_array_ref x = x_array;

	const std::vector<std::ptrdiff_t> axes = { 7 };
	CHECK_THROWS_AS(
		sum(x, make_span(axes), false, context, nullptr),
		std::out_of_range
	);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"a reduction keeps the reduced axes when asked to",
	"[array_reduction]"
)
{
	std::shared_ptr<mock_buffer> x_storage;
	const array x_array = make_operand(x_storage);
	const const_array_ref x = x_array;

	const std::vector<std::ptrdiff_t> axes = { 0 };

	REQUIRE_CALL(*dispatcher, dispatch(
		trompeloeil::_, trompeloeil::_, trompeloeil::_, trompeloeil::_
	))
		.WITH( keeps_dimensions(_1) );

	sum(x, make_span(axes), true, context, nullptr);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"cumulative_sum dispatches a cumulative_sum_operation carrying the "
	"resolved axis",
	"[array_reduction]"
)
{
	std::shared_ptr<mock_buffer> x_storage;
	const array x_array = make_operand(x_storage);
	const const_array_ref x = x_array;

	REQUIRE_CALL(*dispatcher, dispatch(
		trompeloeil::_, trompeloeil::_, trompeloeil::_, trompeloeil::_
	))
		.WITH( is_operation<cumulative_sum_operation>(_1) )
		.WITH( _2.size() == 1 )
		.WITH( _3.size() == 1 )
		.LR_WITH( in_session(_4) )
		.WITH(
			axes_of<cumulative_sum_operation>(_1) ==
				std::vector<std::size_t>{ 1 }
		);

	cumulative_sum(x, -1, context, nullptr);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"cumulative_sum rejects an axis that names none",
	"[array_reduction]"
)
{
	std::shared_ptr<mock_buffer> x_storage;
	const array x_array = make_operand(x_storage);
	const const_array_ref x = x_array;

	CHECK_THROWS_AS(
		cumulative_sum(x, 7, context, nullptr),
		std::out_of_range
	);
}
