// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "comparison_report.hpp"
#include "differential_outcome.hpp"
#include "tolerance.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>

#include <cstddef>
#include <vector>

using namespace rexlib;
using rexlib::cuda::comparison_report;
using rexlib::cuda::differential_outcome;
using rexlib::cuda::tolerance;

namespace
{

comparison_report make_report(unsigned char expected, unsigned char actual)
{
	const std::vector<unsigned char> expected_bytes = { expected };
	const std::vector<unsigned char> actual_bytes = { actual };
	const std::vector<std::size_t> positions = { 0 };
	return comparison_report(
		numerical_type::uint8,
		tolerance(),
		make_span(expected_bytes),
		make_span(actual_bytes),
		make_span(positions)
	);
}

} // anonymous namespace

TEST_CASE(
	"differential_outcome should agree when every output agrees",
	"[differential_outcome][cpu]"
)
{
	const auto agreeing = differential_outcome::make_compared(
		{ make_report(1, 1), make_report(2, 2) }
	);
	const auto differing = differential_outcome::make_compared(
		{ make_report(1, 1), make_report(2, 3) }
	);

	CHECK( agreeing.get_kind() == differential_outcome::kind::compared );
	CHECK( agreeing.get_reports().size() == 2 );
	CHECK( agreeing.agrees() );
	CHECK_FALSE( differing.agrees() );
	CHECK(
		differing.describe() ==
		"output 0: all 1 elements agree\n"
		"output 1: 1 of 1 elements differ\n"
		"  view element 0: expected 2, got 3"
	);
}

TEST_CASE(
	"differential_outcome should agree when neither context has a program",
	"[differential_outcome][cpu]"
)
{
	const auto outcome = differential_outcome::make_unsupported();

	CHECK( outcome.get_kind() == differential_outcome::kind::unsupported );
	CHECK( outcome.agrees() );
	CHECK( outcome.get_reports().size() == 0 );
}

TEST_CASE(
	"differential_outcome should not agree when the run failed",
	"[differential_outcome][cpu]"
)
{
	const auto outcome = differential_outcome::make_failed("it broke");

	CHECK( outcome.get_kind() == differential_outcome::kind::failed );
	CHECK_FALSE( outcome.agrees() );
	CHECK( outcome.describe() == "it broke" );
}
