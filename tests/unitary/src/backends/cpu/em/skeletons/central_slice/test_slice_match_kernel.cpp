// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <backends/cpu/em/skeletons/central_slice/slice_match_kernel.hpp>

#include <backends/cpu/loops/layouts/operand_core.hpp>

#include <rexlib/core/span.hpp>

#include "fixtures/slice_matching_cases.hpp"

#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <cstdlib>
#include <limits>
#include <tuple>
#include <utility>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;
using namespace rexlib::test;
using Catch::Matchers::WithinAbs;

namespace
{

using shift_list = std::vector<std::array<double, 2>>;

const double untouched = -77.0;

/**
 * @brief A slice, an image, a transfer and radial weights of random
 * values, with three shifts.
 */
class match_case
{
public:
	match_case(std::size_t extent, std::vector<double> radial, unsigned seed)
		: m_extent(extent)
		, m_slice(make_matched_samples(extent * (extent / 2 + 1), seed))
		, m_image(make_matched_samples(extent * (extent / 2 + 1), seed + 1))
		, m_transfer(make_matched_values(extent * (extent / 2 + 1), seed + 2))
		, m_radial(std::move(radial))
		, m_shifts({ {{ 0.0, 0.0 }}, {{ 1.25, -0.5 }}, {{ -3.0, 2.75 }} })
	{
	}

	/**
	 * @brief Make every sample a match does not read not a number.
	 */
	void poison_unmatched()
	{
		const auto not_a_number = std::numeric_limits<double>::quiet_NaN();
		const auto h = m_extent / 2 + 1;
		for (std::size_t row = 0; row < m_extent; ++row)
		{
			for (std::size_t column = 0; column < h; ++column)
			{
				if (!is_matched(m_extent, m_radial, row, column))
				{
					const auto position = row * h + column;
					m_slice[position] = { not_a_number, not_a_number };
					m_image[position] = { not_a_number, not_a_number };
					m_transfer[position] = not_a_number;
				}
			}
		}
	}

	std::size_t get_extent() const { return m_extent; }
	const std::vector<std::complex<double>>& get_slice() const
	{
		return m_slice;
	}
	const std::vector<std::complex<double>>& get_image() const
	{
		return m_image;
	}
	const std::vector<double>& get_transfer() const { return m_transfer; }
	const std::vector<double>& get_radial() const { return m_radial; }
	const shift_list& get_shifts() const { return m_shifts; }

	double get_reference_power() const
	{
		return reference_match_power(m_extent, m_slice, m_transfer, m_radial);
	}

	double get_reference_cross(std::size_t shift) const
	{
		return reference_match_cross(
			m_extent,
			m_slice,
			m_image,
			m_transfer,
			m_radial,
			m_shifts[shift][0],
			m_shifts[shift][1]
		);
	}

private:
	std::size_t m_extent;
	std::vector<std::complex<double>> m_slice;
	std::vector<std::complex<double>> m_image;
	std::vector<double> m_transfer;
	std::vector<double> m_radial;
	shift_list m_shifts;
};

template <typename T>
std::vector<T> to_real(const std::vector<double> &values)
{
	std::vector<T> result;
	result.reserve(values.size());
	for (const auto value : values)
	{
		result.push_back(static_cast<T>(value));
	}
	return result;
}

template <typename T>
std::vector<std::complex<T>> to_complex(
	const std::vector<std::complex<double>> &values
)
{
	std::vector<std::complex<T>> result;
	result.reserve(values.size());
	for (const auto &value : values)
	{
		result.emplace_back(
			static_cast<T>(value.real()),
			static_cast<T>(value.imag())
		);
	}
	return result;
}

/**
 * @brief An image stored with a step between its rows and one between its
 * columns.
 *
 * A step of 1 is contiguous, a larger one leaves elements unused in
 * between, and a negative one stores the axis backwards.
 */
template <typename T>
class placed_image
{
public:
	placed_image(
		const match_case &operands,
		std::ptrdiff_t row_step,
		std::ptrdiff_t column_step
	)
		: m_extent(operands.get_extent())
		, m_row_step(row_step)
		, m_column_step(column_step)
		, m_width((m_extent / 2 + 1) * get_magnitude(column_step))
		, m_values(
			m_extent * get_magnitude(row_step) * m_width,
			std::complex<T>(T(55), T(-55))
		)
	{
		const auto h = m_extent / 2 + 1;
		const auto samples = to_complex<T>(operands.get_image());
		for (std::size_t row = 0; row < m_extent; ++row)
		{
			for (std::size_t column = 0; column < h; ++column)
			{
				m_values[locate(row, column)] = samples[row * h + column];
			}
		}
	}

	const std::complex<T>* get_first() const
	{
		return m_values.data() + locate(0, 0);
	}

	operand_core get_core() const
	{
		return operand_core(
			2,
			{{ m_extent, m_extent / 2 + 1, 1 }},
			{{
				m_row_step * static_cast<std::ptrdiff_t>(m_width),
				m_column_step,
				0
			}}
		);
	}

private:
	static std::size_t get_magnitude(std::ptrdiff_t step)
	{
		return static_cast<std::size_t>(std::abs(step));
	}

	static std::size_t place(
		std::size_t index,
		std::size_t extent,
		std::ptrdiff_t step
	)
	{
		const auto forward = step > 0 ? index : extent - 1 - index;
		return forward * get_magnitude(step);
	}

	std::size_t locate(std::size_t row, std::size_t column) const
	{
		return
			place(row, m_extent, m_row_step) * m_width +
			place(column, m_extent / 2 + 1, m_column_step);
	}

	std::size_t m_extent;
	std::ptrdiff_t m_row_step;
	std::ptrdiff_t m_column_step;
	std::size_t m_width;
	std::vector<std::complex<T>> m_values;
};

/**
 * @brief Match the slice of a case against its image.
 *
 * @return std::vector<double> The power, the cross term of each of the
 * selected shifts, and an element the kernel must leave untouched.
 */
template <typename T>
std::vector<double> run_match(
	const match_case &operands,
	const placed_image<T> &placed,
	const std::vector<std::size_t> &selected
)
{
	const auto n = operands.get_extent();
	const auto values = to_complex<T>(operands.get_slice());
	const auto gains = to_real<T>(operands.get_transfer());
	const auto radial = to_real<T>(operands.get_radial());

	slice_match_weights<T> sample_weights(n);
	sample_weights.set_radial_weights(radial.data(), 1);

	const auto &moves = operands.get_shifts();
	shift_phases<T> factors(n);
	factors.resize(moves.size());
	for (std::size_t i = 0; i < moves.size(); ++i)
	{
		factors.set_shift(i, moves[i][0], moves[i][1]);
	}

	slice_match_kernel<T> matcher(n, placed.get_core());
	std::vector<double> result(selected.size() + 2, untouched);
	result[0] = matcher.match(
		values.data(),
		placed.get_first(),
		gains.data(),
		sample_weights,
		factors,
		make_span(selected),
		result.data() + 1
	);
	return result;
}

template <typename T>
std::vector<double> run_match(
	const match_case &operands,
	const std::vector<std::size_t> &selected
)
{
	return run_match<T>(operands, placed_image<T>(operands, 1, 1), selected);
}

std::vector<double> make_radial(std::size_t extent)
{
	std::vector<double> result(extent / 2 + 1);
	for (std::size_t shell = 0; shell < result.size(); ++shell)
	{
		result[shell] = 0.5 + 0.25 * static_cast<double>(shell);
	}
	return result;
}

} // anonymous namespace

TEST_CASE(
	"slice_match_kernel should give the power and the cross term of each "
	"shift",
	"[slice_match_kernel]"
)
{
	const auto n = GENERATE(as<std::size_t>(), 1, 2, 7, 8, 12, 33);
	const match_case operands(n, make_radial(n), 21);

	const auto result = run_match<double>(operands, { 0, 1, 2 });

	CHECK_THAT( result[0], WithinAbs(operands.get_reference_power(), 1e-11) );
	for (std::size_t shift = 0; shift < 3; ++shift)
	{
		CHECK_THAT(
			result[1 + shift],
			WithinAbs(operands.get_reference_cross(shift), 1e-11)
		);
	}
	CHECK( result[4] == untouched );
}

TEST_CASE(
	"slice_match_kernel should match rows wider than the chunk it weighs "
	"at a time",
	"[slice_match_kernel]"
)
{
	const auto n = GENERATE(as<std::size_t>(), 140, 141, 270);
	REQUIRE( n / 2 > cpu::detail::slice_match_chunk_size );
	const match_case operands(n, make_radial(n), 27);

	const auto result = run_match<double>(operands, { 2, 0 });

	CHECK_THAT( result[0], WithinAbs(operands.get_reference_power(), 1e-8) );
	CHECK_THAT( result[1], WithinAbs(operands.get_reference_cross(2), 1e-8) );
	CHECK_THAT( result[2], WithinAbs(operands.get_reference_cross(0), 1e-8) );
}

TEST_CASE(
	"slice_match_kernel should match in single precision",
	"[slice_match_kernel]"
)
{
	const auto n = GENERATE(as<std::size_t>(), 7, 8, 33);
	const match_case operands(n, make_radial(n), 34);

	const auto result = run_match<float>(operands, { 0, 1, 2 });

	CHECK_THAT( result[0], WithinAbs(operands.get_reference_power(), 2e-3) );
	for (std::size_t shift = 0; shift < 3; ++shift)
	{
		CHECK_THAT(
			result[1 + shift],
			WithinAbs(operands.get_reference_cross(shift), 2e-3)
		);
	}
}

TEST_CASE(
	"slice_match_kernel should read no sample past the last shell with a "
	"weight, and multiply by a weight of 0 before it",
	"[slice_match_kernel]"
)
{
	const auto n = GENERATE(as<std::size_t>(), 9, 10);
	std::vector<double> radial(n / 2 + 1, 0.0);
	radial[0] = 1.5;
	radial[2] = 0.75;
	radial[3] = 2.0;
	match_case operands(n, radial, 5);
	operands.poison_unmatched();

	const auto result = run_match<double>(operands, { 0, 1, 2 });

	CHECK_THAT( result[0], WithinAbs(operands.get_reference_power(), 1e-11) );
	for (std::size_t shift = 0; shift < 3; ++shift)
	{
		CHECK_THAT(
			result[1 + shift],
			WithinAbs(operands.get_reference_cross(shift), 1e-11)
		);
	}
}

TEST_CASE(
	"slice_match_kernel should give an image that is not contiguous the "
	"bits of the contiguous one",
	"[slice_match_kernel]"
)
{
	std::ptrdiff_t row_step = 0;
	std::ptrdiff_t column_step = 0;
	std::tie(row_step, column_step) = GENERATE(
		table<std::ptrdiff_t, std::ptrdiff_t>({
			{ 2, 1 },
			{ 1, 2 },
			{ -1, 1 },
			{ 1, -1 },
			{ -2, -3 }
		})
	);
	const auto n = GENERATE(as<std::size_t>(), 7, 8);
	const match_case operands(n, make_radial(n), 8);
	const std::vector<std::size_t> selected = { 0, 1, 2 };

	const auto result = run_match<float>(
		operands,
		placed_image<float>(operands, row_step, column_step),
		selected
	);

	CHECK( result == run_match<float>(operands, selected) );
}

TEST_CASE(
	"slice_match_kernel should match under the listed shifts alone, in "
	"their order",
	"[slice_match_kernel]"
)
{
	const match_case operands(8, make_radial(8), 13);
	const auto all = run_match<double>(operands, { 0, 1, 2 });

	const auto result = run_match<double>(operands, { 2, 0 });

	CHECK( result[0] == all[0] );
	CHECK( result[1] == all[3] );
	CHECK( result[2] == all[1] );
	CHECK( result[3] == untouched );
}

TEST_CASE(
	"slice_match_kernel should give the power when no shift is listed",
	"[slice_match_kernel]"
)
{
	const match_case operands(7, make_radial(7), 13);
	const auto all = run_match<double>(operands, { 0, 1, 2 });

	const auto result = run_match<double>(operands, {});

	CHECK( result[0] == all[0] );
	CHECK( result[1] == untouched );
}

TEST_CASE(
	"slice_match_kernel should give sums of 0 when every radial weight is 0",
	"[slice_match_kernel]"
)
{
	match_case operands(8, std::vector<double>(5, 0.0), 3);
	operands.poison_unmatched();

	const auto result = run_match<double>(operands, { 1, 2 });

	CHECK( result[0] == 0.0 );
	CHECK( result[1] == 0.0 );
	CHECK( result[2] == 0.0 );
}
