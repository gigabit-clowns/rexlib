// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/em/skeletons/central_slice/summed_slice_run.hpp>

#include <backends/cpu/em/skeletons/central_slice/slice_entry.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_frame.hpp>

#include <complex>
#include <cstddef>

using namespace rexlib::cpu;

TEST_CASE(
	"summed_slice_run should hold as many empty sums as its size",
	"[summed_slice_run]"
)
{
	const summed_slice_run<float> run(6, 3);

	REQUIRE( run.get_size() == 3 );
	for (std::size_t index = 0; index < 3; ++index)
	{
		CHECK( run.get_sum(index).get_extent() == 6 );
		CHECK( run.get_sum(index).get_last_shell() == -1 );
	}
}

TEST_CASE(
	"summed_slice_run should hold no sum when its size is 0",
	"[summed_slice_run]"
)
{
	const summed_slice_run<float> run(6, 0);

	CHECK( run.get_size() == 0 );
	CHECK( run.get_entries(0).size() == 0 );
}

TEST_CASE(
	"summed_slice_run should read the state of a sum from its denominator "
	"image",
	"[summed_slice_run]"
)
{
	summed_slice_run<double> run(6, 2);

	run.get_sum(0).get_denominator()[5] = 3.0;
	run.get_sum(1).get_denominator()[5] = 7.0;

	CHECK( run.get_state(0).get_weight(1, 1) == 3.0 );
	CHECK( run.get_state(1).get_weight(1, 1) == 7.0 );
}

TEST_CASE(
	"summed_slice_run should keep the phase factors of every sum apart",
	"[summed_slice_run]"
)
{
	summed_slice_run<double> run(6, 2);
	const std::size_t table_size = 4 + 6;

	for (std::size_t i = 0; i < table_size; ++i)
	{
		run.get_phases(0)[i] = std::complex<double>(1.0, 0.0);
		run.get_phases(1)[i] = std::complex<double>(2.0, 0.0);
	}

	const auto &read = run;
	CHECK( read.get_phases(0)[0] == std::complex<double>(1.0, 0.0) );
	CHECK(
		read.get_phases(0)[table_size - 1] == std::complex<double>(1.0, 0.0)
	);
	CHECK( read.get_phases(1)[0] == std::complex<double>(2.0, 0.0) );
	CHECK(
		read.get_phases(1)[table_size - 1] == std::complex<double>(2.0, 0.0)
	);
}

TEST_CASE(
	"summed_slice_run should keep the entry of every sum",
	"[summed_slice_run]"
)
{
	summed_slice_run<float> run(6, 3);
	const slice_frame frame({{ 1, 0, 0 }}, {{ 0, 1, 0 }}, 2.0);

	run.set_entry(0, slice_entry(frame, 2, 1.0, 0, 0, 0));
	run.set_entry(1, slice_entry(frame, 1, 1.0, 0, 0, 0));
	run.set_entry(2, slice_entry(frame, -1, 1.0, 0, 0, 0));

	CHECK( run.get_entry(0).get_last_shell() == 2 );
	CHECK( run.get_entry(1).get_last_shell() == 1 );
	CHECK( run.get_entry(2).get_last_shell() == -1 );

	const auto entries = run.get_entries(2);
	REQUIRE( entries.size() == 2 );
	CHECK( entries[0].get_last_shell() == 2 );
	CHECK( entries[1].get_last_shell() == 1 );
}
