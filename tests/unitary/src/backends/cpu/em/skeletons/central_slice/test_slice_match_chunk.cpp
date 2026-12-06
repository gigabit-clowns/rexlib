// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <backends/cpu/em/skeletons/central_slice/slice_match_chunk.hpp>

#include "fixtures/slice_matching_cases.hpp"

#include <complex>
#include <cstddef>
#include <limits>
#include <vector>

using namespace rexlib::cpu;
using namespace rexlib::test;
using Catch::Matchers::WithinAbs;

namespace
{

/**
 * @brief A run of samples of a slice and of an image, with the transfer
 * and the match weights of the image.
 */
template <typename T>
class weighed_run
{
public:
	weighed_run(std::size_t sample_count, unsigned seed)
	{
		const auto slice = make_matched_samples(sample_count, seed);
		const auto image = make_matched_samples(sample_count, seed + 1);
		const auto transfer = make_matched_values(sample_count, seed + 2);
		const auto weights = make_matched_values(sample_count, seed + 3);
		for (std::size_t sample = 0; sample < sample_count; ++sample)
		{
			m_slice.emplace_back(slice[sample]);
			m_image.emplace_back(image[sample]);
			m_transfer.push_back(static_cast<T>(transfer[sample]));
			m_weights.push_back(static_cast<T>(weights[sample]));
		}
	}

	/**
	 * @brief Make the samples from a position on not a number.
	 */
	void poison_from(std::size_t first)
	{
		const auto not_a_number = std::numeric_limits<T>::quiet_NaN();
		for (auto sample = first; sample < m_slice.size(); ++sample)
		{
			m_slice[sample] = { not_a_number, not_a_number };
			m_image[sample] = { not_a_number, not_a_number };
			m_transfer[sample] = not_a_number;
			m_weights[sample] = not_a_number;
		}
	}

	void weigh(slice_match_chunk<T> &chunk, std::size_t sample_count) const
	{
		chunk.weigh(
			m_slice.data(),
			m_image.data(),
			m_transfer.data(),
			m_weights.data(),
			sample_count
		);
	}

	/**
	 * @brief The product w c conj(S) X of a sample, in double precision.
	 */
	std::complex<double> get_reference_product(std::size_t sample) const
	{
		const std::complex<double> slice(m_slice[sample]);
		const std::complex<double> image(m_image[sample]);
		const auto scale =
			static_cast<double>(m_weights[sample]) *
			static_cast<double>(m_transfer[sample]);
		return scale * std::conj(slice) * image;
	}

	/**
	 * @brief The power w c^2 |S|^2 of a sample, in double precision.
	 */
	double get_reference_power(std::size_t sample) const
	{
		const std::complex<double> slice(m_slice[sample]);
		const auto transfer = static_cast<double>(m_transfer[sample]);
		return
			static_cast<double>(m_weights[sample]) * transfer * transfer *
			std::norm(slice);
	}

private:
	std::vector<std::complex<T>> m_slice;
	std::vector<std::complex<T>> m_image;
	std::vector<T> m_transfer;
	std::vector<T> m_weights;
};

} // anonymous namespace

TEST_CASE(
	"slice_match_chunk should hold the product and the power of every "
	"sample of a run",
	"[slice_match_chunk]"
)
{
	const auto sample_count = GENERATE(
		as<std::size_t>(), 1, 7, 33, slice_match_chunk<double>::size
	);
	const weighed_run<double> run(sample_count, 41);
	slice_match_chunk<double> chunk;

	run.weigh(chunk, sample_count);

	for (std::size_t sample = 0; sample < sample_count; ++sample)
	{
		const auto product = run.get_reference_product(sample);
		CHECK_THAT(
			chunk.get_real()[sample],
			WithinAbs(product.real(), 1e-15)
		);
		CHECK_THAT(
			chunk.get_imaginary()[sample],
			WithinAbs(product.imag(), 1e-15)
		);
		CHECK_THAT(
			chunk.get_powers()[sample],
			WithinAbs(run.get_reference_power(sample), 1e-15)
		);
	}
}

TEST_CASE(
	"slice_match_chunk should weigh single-precision samples",
	"[slice_match_chunk]"
)
{
	const std::size_t sample_count = 40;
	const weighed_run<float> run(sample_count, 42);
	slice_match_chunk<float> chunk;

	run.weigh(chunk, sample_count);

	for (std::size_t sample = 0; sample < sample_count; ++sample)
	{
		const auto product = run.get_reference_product(sample);
		CHECK_THAT( chunk.get_real()[sample], WithinAbs(product.real(), 1e-6) );
		CHECK_THAT(
			chunk.get_imaginary()[sample],
			WithinAbs(product.imag(), 1e-6)
		);
		CHECK_THAT(
			chunk.get_powers()[sample],
			WithinAbs(run.get_reference_power(sample), 1e-6)
		);
	}
}

TEST_CASE(
	"slice_match_chunk should take nothing from the samples past a run",
	"[slice_match_chunk]"
)
{
	const std::size_t sample_count = 21;
	const weighed_run<double> clean(slice_match_chunk<double>::size, 43);
	auto poisoned = clean;
	poisoned.poison_from(sample_count);
	slice_match_chunk<double> expected;
	slice_match_chunk<double> chunk;

	clean.weigh(expected, sample_count);
	poisoned.weigh(chunk, sample_count);

	for (std::size_t sample = 0; sample < sample_count; ++sample)
	{
		CHECK( chunk.get_real()[sample] == expected.get_real()[sample] );
		CHECK(
			chunk.get_imaginary()[sample] == expected.get_imaginary()[sample]
		);
		CHECK( chunk.get_powers()[sample] == expected.get_powers()[sample] );
	}
}

TEST_CASE(
	"slice_match_chunk should replace what it held when it weighs again",
	"[slice_match_chunk]"
)
{
	const std::size_t sample_count = 12;
	const weighed_run<double> first(sample_count, 44);
	const weighed_run<double> second(sample_count, 48);
	slice_match_chunk<double> expected;
	slice_match_chunk<double> chunk;
	second.weigh(expected, sample_count);

	first.weigh(chunk, sample_count);
	second.weigh(chunk, sample_count);

	for (std::size_t sample = 0; sample < sample_count; ++sample)
	{
		CHECK( chunk.get_real()[sample] == expected.get_real()[sample] );
		CHECK(
			chunk.get_imaginary()[sample] == expected.get_imaginary()[sample]
		);
		CHECK( chunk.get_powers()[sample] == expected.get_powers()[sample] );
	}
}
