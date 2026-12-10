// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <backends/cpu/em/skeletons/central_slice/slice_sum_kernel.hpp>

#include <backends/cpu/em/parameters/ctf_optics/make_ctf_phase_coefficients.hpp>
#include <backends/cpu/em/programs/reconstruction/insert_ctf_slices/ctf_weight.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/em/programs/reconstruction/insert_slices/unit_weight.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/em/programs/reconstruction/insert_weighted_slices/spectrum_weight.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/em/skeletons/central_slice/shift_phases.hpp>
#include <backends/cpu/em/skeletons/central_slice/summed_slice.hpp>
#include <backends/cpu/loops/layouts/operand_core.hpp>

#include <rexlib/core/span.hpp>

#include "fixtures/slice_insertion_cases.hpp"

#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <limits>
#include <random>
#include <utility>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;
using namespace rexlib::test;

namespace
{

using complex_list = std::vector<std::complex<double>>;
using real_list = std::vector<double>;
using position_list = std::vector<std::size_t>;

const double two_pi = 6.283185307179586476925286766559;

complex_list make_samples(std::size_t sample_count, unsigned seed)
{
	std::mt19937 engine(seed);
	std::uniform_real_distribution<double> unit(-1.0, 1.0);
	complex_list result(sample_count);
	for (auto &value : result)
	{
		const auto real = unit(engine);
		value = std::complex<double>(real, unit(engine));
	}
	return result;
}

real_list make_positive_values(std::size_t value_count, unsigned seed)
{
	std::mt19937 engine(seed);
	std::uniform_real_distribution<double> positive(0.5, 1.5);
	real_list result(value_count);
	for (auto &value : result)
	{
		value = positive(engine);
	}
	return result;
}

template <typename T>
std::vector<T> convert(const real_list &values)
{
	std::vector<T> result;
	for (const auto value : values)
	{
		result.push_back(static_cast<T>(value));
	}
	return result;
}

template <typename T>
std::vector<std::complex<T>> convert(const complex_list &values)
{
	std::vector<std::complex<T>> result;
	for (const auto &value : values)
	{
		result.emplace_back(
			static_cast<T>(value.real()), static_cast<T>(value.imag())
		);
	}
	return result;
}

/**
 * @brief The core of a contiguous image of an extent.
 */
operand_core image_core_of(std::size_t extent)
{
	const auto h = extent / 2 + 1;
	return operand_core(
		2, {{ extent, h, 1 }}, {{ static_cast<std::ptrdiff_t>(h), 1, 0 }}
	);
}

/**
 * @brief The core of contiguous radial weights of an extent.
 */
operand_core radial_core_of(std::size_t extent)
{
	return operand_core(1, {{ extent / 2 + 1, 1, 1 }}, {{ 1, 0, 0 }});
}

/**
 * @brief The shifts of a case, and the weights of the ones an image is
 * added under.
 */
class shift_run
{
public:
	shift_run()
		: m_shifts({
			{{ 0.0, 0.0 }}, {{ 1.25, -0.5 }}, {{ 7.0, 7.0 }}, {{ -3.0, 2.75 }}
		})
		, m_positions({ 0, 1, 3 })
		, m_weights({ 0.5, -1.25, 2.0 })
	{
	}

	template <typename T>
	shift_phases<T> make_phases(std::size_t extent) const
	{
		shift_phases<T> result(extent);
		result.resize(m_shifts.size());
		for (std::size_t i = 0; i < m_shifts.size(); ++i)
		{
			result.set_shift(i, m_shifts[i][0], m_shifts[i][1]);
		}
		return result;
	}

	const position_list& get_positions() const { return m_positions; }

	const real_list& get_weights() const { return m_weights; }

	/**
	 * @brief The sum over the shifts of w exp(2 pi i k . s / n).
	 */
	std::complex<double> factor_at(
		std::size_t extent,
		double k_x,
		double k_y
	) const
	{
		std::complex<double> result;
		for (std::size_t i = 0; i < m_positions.size(); ++i)
		{
			const auto &shift = m_shifts[m_positions[i]];
			result += m_weights[i] * std::polar(
				1.0,
				two_pi * (k_x * shift[0] + k_y * shift[1]) /
					static_cast<double>(extent)
			);
		}
		return result;
	}

	double get_weight() const
	{
		double result = 0.0;
		for (const auto weight : m_weights)
		{
			result += weight;
		}
		return result;
	}

private:
	std::vector<std::array<double, 2>> m_shifts;
	position_list m_positions;
	real_list m_weights;
};

/**
 * @brief The numerator and the denominator of a summed slice, in double.
 */
class expected_sum
{
public:
	explicit expected_sum(std::size_t extent)
		: m_extent(extent)
		, m_numerator(extent * (extent / 2 + 1))
		, m_denominator(extent * (extent / 2 + 1))
	{
	}

	/**
	 * @brief Add an image as the kernel states it.
	 *
	 * @param numerator_weight The weight a of a sample, from its
	 * frequencies along x and y and its position.
	 * @param denominator_weight The weight b of a sample, likewise.
	 */
	template <typename NumeratorWeight, typename DenominatorWeight>
	void add(
		const complex_list &samples,
		const real_list &radial_weights,
		const shift_run &run,
		const NumeratorWeight &numerator_weight,
		const DenominatorWeight &denominator_weight
	)
	{
		const auto n = static_cast<std::ptrdiff_t>(m_extent);
		const auto h = n / 2 + 1;
		std::ptrdiff_t last_shell = -1;
		for (std::ptrdiff_t shell = 0; shell < h; ++shell)
		{
			if (radial_weights[shell] != 0.0)
			{
				last_shell = shell;
			}
		}

		for (std::ptrdiff_t row = 0; row < n; ++row)
		for (std::ptrdiff_t column = 0; column < h; ++column)
		{
			const auto k_y = row <= n / 2 ? row : row - n;
			const auto on_nyquist =
				n % 2 == 0 && (row == n / 2 || column == n / 2);
			const auto shell = static_cast<std::ptrdiff_t>(
				std::floor(std::hypot(column, k_y) + 0.5)
			);
			if (on_nyquist || shell > last_shell)
			{
				continue;
			}
			const auto radial_weight = radial_weights[shell];
			if (radial_weight == 0.0)
			{
				continue;
			}

			const auto index = static_cast<std::size_t>(row * h + column);
			const auto k_x_value = static_cast<double>(column);
			const auto k_y_value = static_cast<double>(k_y);
			m_numerator[index] +=
				radial_weight *
				numerator_weight(k_x_value, k_y_value, index) *
				samples[index] *
				run.factor_at(m_extent, k_x_value, k_y_value);
			m_denominator[index] +=
				radial_weight *
				denominator_weight(k_x_value, k_y_value, index) *
				run.get_weight();
		}
	}

	const complex_list& get_numerator() const { return m_numerator; }

	const real_list& get_denominator() const { return m_denominator; }

private:
	std::size_t m_extent;
	complex_list m_numerator;
	real_list m_denominator;
};

double unit_at(double, double, std::size_t)
{
	return 1.0;
}

/**
 * @brief Add every row of a contiguous image to a summed slice under the
 * shifts of a run.
 */
template <typename SampleWeight, typename T>
void add_image(
	const std::vector<std::complex<T>> &samples,
	const typename SampleWeight::template slice_state<T> &image_state,
	const std::vector<T> &radial_weights,
	const shift_run &run,
	summed_slice<T> &result
)
{
	const auto extent = result.get_extent();
	slice_sum_kernel<T, SampleWeight> kernel(
		extent, image_core_of(extent), radial_core_of(extent)
	);
	const auto run_phases = run.make_phases<T>(extent);
	const auto run_weights = convert<T>(run.get_weights());
	kernel.add(
		samples.data(),
		image_state,
		radial_weights.data(),
		run_phases,
		make_span(run.get_positions()),
		make_span(run_weights),
		0,
		extent,
		result
	);
}

template <typename T>
void check_sum(
	const summed_slice<T> &result,
	const expected_sum &expected,
	double tolerance
)
{
	const auto extent = result.get_extent();
	const auto sample_count = extent * (extent / 2 + 1);
	for (std::size_t i = 0; i < sample_count; ++i)
	{
		INFO( "sample " << i );
		const std::complex<double> value(
			static_cast<double>(result.get_numerator()[i].real()),
			static_cast<double>(result.get_numerator()[i].imag())
		);
		CHECK( std::abs(value - expected.get_numerator()[i]) <= tolerance );
		CHECK(
			std::abs(
				static_cast<double>(result.get_denominator()[i]) -
				expected.get_denominator()[i]
			) <= tolerance
		);
	}
}

} // anonymous namespace

TEST_CASE(
	"slice_sum_kernel should add an image under its shifts as its formula "
	"states",
	"[slice_sum_kernel]"
)
{
	const std::size_t n = GENERATE(7, 8, 140);
	INFO( "n = " << n );
	const auto h = n / 2 + 1;
	const auto samples = make_samples(n * h, 3);
	const auto radial_weights = make_positive_values(h, 4);
	const shift_run run;
	expected_sum expected(n);
	expected.add(samples, radial_weights, run, unit_at, unit_at);

	SECTION( "in float64" )
	{
		summed_slice<double> result(n);
		add_image<unit_weight, double>(
			samples,
			unit_weight::slice_state<double>(unit_weight::parameters_type()),
			radial_weights,
			run,
			result
		);

		check_sum(result, expected, 1e-12);
	}

	SECTION( "in float32" )
	{
		summed_slice<float> result(n);
		add_image<unit_weight, float>(
			convert<float>(samples),
			unit_weight::slice_state<float>(unit_weight::parameters_type()),
			convert<float>(radial_weights),
			run,
			result
		);

		check_sum(result, expected, 2e-5);
	}
}

TEST_CASE(
	"slice_sum_kernel should add every image to what the summed slice holds",
	"[slice_sum_kernel]"
)
{
	const std::size_t n = 8;
	const auto h = n / 2 + 1;
	const auto first = make_samples(n * h, 5);
	const auto second = make_samples(n * h, 6);
	const auto wide = make_positive_values(h, 7);
	auto narrow = make_positive_values(h, 8);
	narrow[3] = 0.0;
	narrow[4] = 0.0;
	const shift_run run;
	const unit_weight::slice_state<double> image_state{
		unit_weight::parameters_type()
	};
	summed_slice<double> result(n);

	add_image<unit_weight, double>(first, image_state, narrow, run, result);
	add_image<unit_weight, double>(second, image_state, wide, run, result);

	expected_sum expected(n);
	expected.add(first, narrow, run, unit_at, unit_at);
	expected.add(second, wide, run, unit_at, unit_at);
	check_sum(result, expected, 1e-12);
}

TEST_CASE(
	"slice_sum_kernel should weigh the numerator and the denominator with "
	"the sample weights of its policy",
	"[slice_sum_kernel]"
)
{
	const std::size_t n = GENERATE(7, 8);
	INFO( "n = " << n );
	const auto h = n / 2 + 1;
	const auto samples = make_samples(n * h, 9);
	const auto radial_weights = make_positive_values(h, 10);
	const shift_run run;
	summed_slice<double> result(n);
	expected_sum expected(n);

	SECTION( "of a spectrum" )
	{
		const auto spectrum = make_positive_values(n * h, 11);
		add_image<spectrum_weight, double>(
			samples,
			spectrum_weight::slice_state<double>(
				spectrum_weight::parameters_type(),
				spectrum.data(),
				image_core_of(n)
			),
			radial_weights,
			run,
			result
		);

		expected.add(
			samples,
			radial_weights,
			run,
			unit_at,
			[&] (double, double, std::size_t index) { return spectrum[index]; }
		);
		check_sum(result, expected, 1e-12);
	}

	SECTION( "of a CTF" )
	{
		const real_list ctf = { 15000.0, 12000.0, 0.4, 0.2 };
		add_image<ctf_weight, double>(
			samples,
			ctf_weight::slice_state<double>(
				make_ctf_phase_coefficients(make_optics(), case_pixel_size, n),
				ctf.data(),
				operand_core(1, {{ 4, 1, 1 }}, {{ 1, 0, 0 }})
			),
			radial_weights,
			run,
			result
		);

		const auto transfer = [&] (double k_x, double k_y, std::size_t)
		{
			return reference_ctf(ctf.data(), n, k_x, k_y);
		};
		expected.add(
			samples,
			radial_weights,
			run,
			transfer,
			[&] (double k_x, double k_y, std::size_t index)
			{
				return std::pow(transfer(k_x, k_y, index), 2);
			}
		);
		check_sum(result, expected, 1e-9);
	}
}

TEST_CASE(
	"slice_sum_kernel should add nothing at a sample whose radial weight "
	"is 0, whatever it holds",
	"[slice_sum_kernel]"
)
{
	const std::size_t n = GENERATE(9, 10);
	INFO( "n = " << n );
	const auto h = n / 2 + 1;
	const auto not_a_number = std::numeric_limits<double>::quiet_NaN();
	const auto clean_samples = make_samples(n * h, 12);
	const auto clean_spectrum = make_positive_values(n * h, 13);
	// The shell 2 weighs 0 within the disc, and the shells after 3 too.
	auto radial_weights = make_positive_values(h, 14);
	radial_weights[2] = 0.0;
	for (std::size_t shell = 4; shell < h; ++shell)
	{
		radial_weights[shell] = 0.0;
	}
	const shift_run run;
	expected_sum expected(n);
	expected.add(
		clean_samples,
		radial_weights,
		run,
		unit_at,
		[&] (double, double, std::size_t index)
		{
			return clean_spectrum[index];
		}
	);

	// Whatever adds nothing holds not a number.
	auto samples = clean_samples;
	auto spectrum = clean_spectrum;
	for (std::size_t i = 0; i < n * h; ++i)
	{
		if (expected.get_denominator()[i] == 0.0)
		{
			samples[i] = std::complex<double>(not_a_number, not_a_number);
			spectrum[i] = not_a_number;
		}
	}
	summed_slice<double> result(n);

	add_image<spectrum_weight, double>(
		samples,
		spectrum_weight::slice_state<double>(
			spectrum_weight::parameters_type(),
			spectrum.data(),
			image_core_of(n)
		),
		radial_weights,
		run,
		result
	);

	check_sum(result, expected, 1e-12);
}

TEST_CASE(
	"slice_sum_kernel should keep a weight that is not a number out of the "
	"samples whose radial weight is 0",
	"[slice_sum_kernel]"
)
{
	const std::size_t n = 8;
	const auto h = n / 2 + 1;
	const auto samples = make_samples(n * h, 15);
	const real_list radial_weights = { 1.0, 0.0, 1.0, 0.0, 0.0 };
	const shift_phases<double> run_phases = shift_run().make_phases<double>(n);
	const position_list positions = { 1 };
	const real_list weights = { std::numeric_limits<double>::quiet_NaN() };
	slice_sum_kernel<double, unit_weight> kernel(
		n, image_core_of(n), radial_core_of(n)
	);
	summed_slice<double> result(n);

	kernel.add(
		samples.data(),
		unit_weight::slice_state<double>(unit_weight::parameters_type()),
		radial_weights.data(),
		run_phases,
		make_span(positions),
		make_span(weights),
		0,
		n,
		result
	);

	// The sample (0, 1) is in the shell 1 and (0, 2) in the shell 2.
	CHECK( result.get_numerator()[1] == std::complex<double>() );
	CHECK( result.get_denominator()[1] == 0.0 );
	CHECK( std::isnan(result.get_numerator()[2].real()) );
	CHECK( std::isnan(result.get_denominator()[2]) );
}

TEST_CASE(
	"slice_sum_kernel should add nothing for radial weights that are all 0 "
	"or for no shift",
	"[slice_sum_kernel]"
)
{
	const std::size_t n = 8;
	const auto h = n / 2 + 1;
	const auto samples = make_samples(n * h, 16);
	const auto run_phases = shift_run().make_phases<double>(n);
	const unit_weight::slice_state<double> image_state{
		unit_weight::parameters_type()
	};
	slice_sum_kernel<double, unit_weight> kernel(
		n, image_core_of(n), radial_core_of(n)
	);
	summed_slice<double> result(n);

	SECTION( "radial weights that are all 0" )
	{
		const real_list radial_weights(h, 0.0);
		const position_list positions = { 0 };
		const real_list weights = { 1.0 };

		kernel.add(
			samples.data(),
			image_state,
			radial_weights.data(),
			run_phases,
			make_span(positions),
			make_span(weights),
			0,
			n,
			result
		);
	}

	SECTION( "no shift" )
	{
		const real_list radial_weights(h, 1.0);

		kernel.add(
			samples.data(),
			image_state,
			radial_weights.data(),
			run_phases,
			span<const std::size_t>(),
			span<const double>(),
			0,
			n,
			result
		);
	}

	check_sum(result, expected_sum(n), 0.0);
}

TEST_CASE(
	"slice_sum_kernel should add the rows it is given and leave the others "
	"and the shells as they were",
	"[slice_sum_kernel]"
)
{
	const std::size_t n = GENERATE(7, 8);
	INFO( "n = " << n );
	const auto h = n / 2 + 1;
	const auto samples = make_samples(n * h, 21);
	const auto radial_weights = make_positive_values(h, 22);
	const shift_run run;
	const unit_weight::slice_state<double> image_state{
		unit_weight::parameters_type()
	};
	summed_slice<double> whole(n);
	add_image<unit_weight, double>(
		samples, image_state, radial_weights, run, whole
	);

	const std::size_t first_row = 2;
	const std::size_t last_row = 5;
	slice_sum_kernel<double, unit_weight> kernel(
		n, image_core_of(n), radial_core_of(n)
	);
	const auto run_phases = run.make_phases<double>(n);
	summed_slice<double> result(n);
	kernel.add(
		samples.data(),
		image_state,
		radial_weights.data(),
		run_phases,
		make_span(run.get_positions()),
		make_span(run.get_weights()),
		first_row,
		last_row,
		result
	);

	for (std::size_t row = 0; row < n; ++row)
	for (std::size_t column = 0; column < h; ++column)
	{
		INFO( "row " << row << ", column " << column );
		const auto index = row * h + column;
		const bool is_added = row >= first_row && row < last_row;
		CHECK(
			result.get_numerator()[index] ==
			(is_added ? whole.get_numerator()[index] : std::complex<double>())
		);
		CHECK(
			result.get_denominator()[index] ==
			(is_added ? whole.get_denominator()[index] : 0.0)
		);
	}
	CHECK( result.get_last_shell() == -1 );
}

TEST_CASE(
	"slice_sum_kernel should read an image and its radial weights through "
	"their strides",
	"[slice_sum_kernel]"
)
{
	const std::size_t n = 8;
	const auto h = n / 2 + 1;
	const auto samples = make_samples(n * h, 17);
	const auto radial_weights = make_positive_values(h, 18);
	const shift_run run;
	const unit_weight::slice_state<double> image_state{
		unit_weight::parameters_type()
	};
	summed_slice<double> contiguous(n);
	add_image<unit_weight, double>(
		samples, image_state, radial_weights, run, contiguous
	);

	// The rows run backwards and the columns skip one sample; the radial
	// weights skip two.
	complex_list strided_samples(2 * n * h, std::complex<double>(99.0, 99.0));
	for (std::size_t row = 0; row < n; ++row)
	for (std::size_t column = 0; column < h; ++column)
	{
		strided_samples[(n - 1 - row) * 2 * h + 2 * column] =
			samples[row * h + column];
	}
	real_list strided_radial(3 * h, 99.0);
	for (std::size_t shell = 0; shell < h; ++shell)
	{
		strided_radial[3 * shell] = radial_weights[shell];
	}
	slice_sum_kernel<double, unit_weight> kernel(
		n,
		operand_core(
			2,
			{{ n, h, 1 }},
			{{ -2 * static_cast<std::ptrdiff_t>(h), 2, 0 }}
		),
		operand_core(1, {{ h, 1, 1 }}, {{ 3, 0, 0 }})
	);
	const auto run_phases = run.make_phases<double>(n);
	summed_slice<double> strided(n);

	kernel.add(
		strided_samples.data() + (n - 1) * 2 * h,
		image_state,
		strided_radial.data(),
		run_phases,
		make_span(run.get_positions()),
		make_span(run.get_weights()),
		0,
		n,
		strided
	);

	const auto sample_count = n * h;
	CHECK(
		complex_list(
			strided.get_numerator(), strided.get_numerator() + sample_count
		) ==
		complex_list(
			contiguous.get_numerator(),
			contiguous.get_numerator() + sample_count
		)
	);
	CHECK(
		real_list(
			strided.get_denominator(),
			strided.get_denominator() + sample_count
		) ==
		real_list(
			contiguous.get_denominator(),
			contiguous.get_denominator() + sample_count
		)
	);
}
