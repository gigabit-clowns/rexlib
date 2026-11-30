// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/em/parameters/gridding_window/visit_gridding_window.hpp> // editorconfig-checker-disable-line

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
	"visit_gridding_window should visit a box_window for the nearest "
	"profile",
	"[visit_gridding_window]"
)
{
	const auto window = em::gridding_window::nearest();

	const auto visited = visit_gridding_window<float>(window, evaluator_of());

	CHECK( visited == evaluator::box );
}

TEST_CASE(
	"visit_gridding_window should visit a triangle_window for the linear "
	"profile",
	"[visit_gridding_window]"
)
{
	const auto window = em::gridding_window::linear();

	const auto visited = visit_gridding_window<float>(window, evaluator_of());

	CHECK( visited == evaluator::triangle );
}

TEST_CASE(
	"visit_gridding_window should visit a kaiser_bessel_window of the type "
	"it is asked for",
	"[visit_gridding_window]"
)
{
	const auto window = em::gridding_window::kaiser_bessel(1.5, 4.0);

	CHECK(
		visit_gridding_window<float>(window, evaluator_of()) ==
		evaluator::single_kaiser_bessel
	);
	CHECK(
		visit_gridding_window<double>(window, evaluator_of()) ==
		evaluator::double_kaiser_bessel
	);
}

TEST_CASE(
	"visit_gridding_window should build the kaiser_bessel_window from the "
	"half-width of the window",
	"[visit_gridding_window]"
)
{
	const auto window = em::gridding_window::kaiser_bessel(1.5, 4.0);

	const auto taps = visit_gridding_window<float>(window, tap_count_of());

	CHECK( taps == 3 );
}
