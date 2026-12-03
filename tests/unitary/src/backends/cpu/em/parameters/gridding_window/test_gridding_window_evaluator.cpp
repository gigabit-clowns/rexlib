// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/em/parameters/gridding_window/gridding_window_evaluator.hpp> // editorconfig-checker-disable-line

#include <rexlib/em/ops/parameters/gridding_window.hpp>

#include <cstddef>

using namespace rexlib;
using namespace rexlib::cpu;

namespace
{

enum class evaluator
{
	box,
	triangle,
	single_kaiser_bessel,
	double_kaiser_bessel
};

struct evaluator_of
{
	evaluator operator()(const box_window&) const noexcept
	{
		return evaluator::box;
	}

	evaluator operator()(const triangle_window&) const noexcept
	{
		return evaluator::triangle;
	}

	evaluator operator()(const kaiser_bessel_window<float>&) const noexcept
	{
		return evaluator::single_kaiser_bessel;
	}

	evaluator operator()(const kaiser_bessel_window<double>&) const noexcept
	{
		return evaluator::double_kaiser_bessel;
	}
};

struct tap_count_of
{
	template <typename Window>
	std::size_t operator()(const Window &window) const noexcept
	{
		return window.get_tap_count();
	}
};

} // anonymous namespace

TEST_CASE(
	"gridding_window_evaluator should hold a box_window for the nearest "
	"profile",
	"[gridding_window_evaluator]"
)
{
	const gridding_window_evaluator<float> held(
		em::gridding_window::nearest()
	);

	CHECK( held.visit(evaluator_of()) == evaluator::box );
}

TEST_CASE(
	"gridding_window_evaluator should hold a triangle_window for the "
	"linear profile",
	"[gridding_window_evaluator]"
)
{
	const gridding_window_evaluator<float> held(
		em::gridding_window::linear()
	);

	CHECK( held.visit(evaluator_of()) == evaluator::triangle );
}

TEST_CASE(
	"gridding_window_evaluator should hold a kaiser_bessel_window of its "
	"type",
	"[gridding_window_evaluator]"
)
{
	const auto window = em::gridding_window::kaiser_bessel(1.5, 4.0);

	CHECK(
		gridding_window_evaluator<float>(window).visit(evaluator_of()) ==
		evaluator::single_kaiser_bessel
	);
	CHECK(
		gridding_window_evaluator<double>(window).visit(evaluator_of()) ==
		evaluator::double_kaiser_bessel
	);
}

TEST_CASE(
	"gridding_window_evaluator should build the kaiser_bessel_window from "
	"the half-width of the window",
	"[gridding_window_evaluator]"
)
{
	const gridding_window_evaluator<float> held(
		em::gridding_window::kaiser_bessel(1.5, 4.0)
	);

	CHECK( held.visit(tap_count_of()) == 3 );
}

TEST_CASE(
	"gridding_window_evaluator should keep its evaluator when copied",
	"[gridding_window_evaluator]"
)
{
	const gridding_window_evaluator<double> held(
		em::gridding_window::kaiser_bessel(2.0, 9.0)
	);

	const auto copy = held;

	CHECK( copy.visit(evaluator_of()) == evaluator::double_kaiser_bessel );
	CHECK( copy.visit(tap_count_of()) == 4 );
}
