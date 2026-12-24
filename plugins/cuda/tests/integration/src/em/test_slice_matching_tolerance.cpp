// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "../test_fixture.hpp"
#include "slice_matching_tolerance.hpp"

#include <rexlib/core/hardware/memory_resource_affinity.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/ndarray/array_descriptor.hpp>
#include <rexlib/core/ndarray/array_ref.hpp>
#include <rexlib/core/ndarray/const_array_ref.hpp>
#include <rexlib/core/ndarray/host_access.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/em/functional/alignment.hpp>
#include <rexlib/em/ops/parameters/ctf_optics.hpp>
#include <rexlib/em/ops/parameters/gridding_window.hpp>
#include <rexlib/functional/creation.hpp>

#include <cmath>
#include <cstddef>
#include <limits>
#include <random>
#include <utility>
#include <vector>

using namespace rexlib;

namespace
{

/// The size of a pixel of the cases, in angstroms.
const double pixel_size = 2.0;

em::ctf_optics make_optics()
{
	return em::ctf_optics(300.0, 2.7, 0.1);
}

/// A contiguous array in host memory of the values given, real or the
/// interleaved parts of complex ones.
array make_values(
	const std::vector<std::size_t> &extents,
	numerical_type type,
	const std::vector<double> &values,
	const execution_context &context
)
{
	auto result = empty(
		make_contiguous_array_descriptor(make_span(extents), type),
		memory_resource_affinity::host,
		context
	);
	auto *data = get_host_data(array_ref(result));
	const auto is_single =
		type == numerical_type::float32 ||
		type == numerical_type::complex_float32;
	for (std::size_t i = 0; i < values.size(); ++i)
	{
		if (is_single)
		{
			static_cast<float*>(data)[i] = static_cast<float>(values[i]);
		}
		else
		{
			static_cast<double*>(data)[i] = values[i];
		}
	}
	return result;
}

/// The values of one hypothesis: an image of n samples a side against a
/// slice of a volume of N.
struct hypothesis
{
	std::size_t n;
	std::size_t N;
	double prior;
	/// n (n / 2 + 1) complex samples.
	std::vector<double> image;
	/// N N (N / 2 + 1) complex voxels.
	std::vector<double> volume;
	std::vector<double> transform;
	std::vector<double> shift;
	/// The defoci, the angle and the phase shift.
	std::vector<double> transfer;
	std::vector<double> radial;

	hypothesis(std::size_t slice_extent, std::size_t volume_extent)
		: n(slice_extent)
		, N(volume_extent)
		, prior(0.0)
		, image(2 * n * (n / 2 + 1), 0.0)
		, volume(2 * N * N * (N / 2 + 1), 0.0)
		, transform(12, 0.0)
		, shift(2, 0.0)
		, transfer{ 21000.0, 19000.0, 0.4, 0.1 }
		, radial(n / 2 + 1, 1.0)
	{
		transform[0] = 1.0;
		transform[5] = 1.0;
		transform[10] = 1.0;
	}

	/// Draw the image, the volume, the transform and the shift.
	void draw(unsigned seed)
	{
		std::mt19937 generator(seed);
		std::uniform_real_distribution<double> unit(-1.0, 1.0);
		for (auto &value : image)
		{
			value = unit(generator);
		}
		for (auto &value : volume)
		{
			value = unit(generator);
		}
		for (auto &value : transform)
		{
			value = 1.2 * unit(generator);
		}
		for (auto &value : shift)
		{
			value = 3.0 * unit(generator);
		}
		prior = unit(generator);
	}
};

/// The inputs of a hypothesis in a real type, in host memory.
std::vector<array> make_inputs(
	const hypothesis &values,
	numerical_type type,
	const execution_context &context
)
{
	const auto complex_type = type == numerical_type::float32
		? numerical_type::complex_float32
		: numerical_type::complex_float64;
	const auto n = values.n;
	const auto N = values.N;
	// An array is moved, which a list of initializers does not do.
	std::vector<array> inputs;
	inputs.push_back(make_values({}, type, { values.prior }, context));
	inputs.push_back(
		make_values({ n, n / 2 + 1 }, complex_type, values.image, context)
	);
	inputs.push_back(
		make_values({ N, N, N / 2 + 1 }, complex_type, values.volume, context)
	);
	inputs.push_back(make_values({ 3, 4 }, type, values.transform, context));
	inputs.push_back(make_values({ 2 }, type, values.shift, context));
	inputs.push_back(make_values({ 4 }, type, values.transfer, context));
	inputs.push_back(make_values({ n / 2 + 1 }, type, values.radial, context));
	return inputs;
}

/// The score of the CPU and how far another may lie from it.
struct scored
{
	double score;
	double distance;
};

scored score(
	const hypothesis &values,
	numerical_type type,
	const em::gridding_window &window,
	const execution_context &context
)
{
	const auto inputs = make_inputs(values, type, context);
	const auto result = em::match_ctf_slices_likelihood(
		inputs[0], inputs[1], inputs[2], inputs[3], inputs[4], inputs[5],
		inputs[6], window, make_optics(), pixel_size, context
	);
	const std::vector<const_array_ref> references(
		inputs.begin(), inputs.end()
	);
	const auto distances = cuda::measure_slice_matching_distances(
		make_span(references), window, make_optics(), pixel_size
	);
	REQUIRE( distances.size() == 1 );
	const auto *data = get_host_data(const_array_ref(result));
	return {
		type == numerical_type::float32
			? static_cast<double>(*static_cast<const float*>(data))
			: *static_cast<const double*>(data),
		distances[0]
	};
}

/// The sums of the CPU at each shell of an output of a correlation, and
/// how far another's may lie from them.
struct correlated
{
	std::vector<double> sums;
	std::vector<double> distances;
};

/**
 * @brief Correlate a hypothesis under some shifts of their own weights,
 * all with an accumulator of 0 but the first shell's, which is the prior.
 *
 * @param shifts Per shift, its two components.
 * @param weights Per shift, its weight.
 * @param output 0 for the cross terms, 1 for the power.
 */
correlated correlate(
	const hypothesis &values,
	const std::vector<double> &shifts,
	const std::vector<double> &weights,
	std::size_t output,
	numerical_type type,
	const em::gridding_window &window,
	const execution_context &context
)
{
	const auto complex_type = type == numerical_type::float32
		? numerical_type::complex_float32
		: numerical_type::complex_float64;
	const auto n = values.n;
	const auto h = n / 2 + 1;
	const auto N = values.N;
	std::vector<double> accumulator(h, 0.0);
	accumulator[0] = values.prior;
	std::vector<array> inputs;
	for (int i = 0; i < 2; ++i)
	{
		inputs.push_back(make_values({ h }, type, accumulator, context));
	}
	inputs.push_back(
		make_values({ n, n / 2 + 1 }, complex_type, values.image, context)
	);
	inputs.push_back(
		make_values({ N, N, N / 2 + 1 }, complex_type, values.volume, context)
	);
	inputs.push_back(make_values({ 3, 4 }, type, values.transform, context));
	inputs.push_back(
		make_values({ weights.size(), 2 }, type, shifts, context)
	);
	inputs.push_back(make_values({ 4 }, type, values.transfer, context));
	inputs.push_back(make_values({ weights.size() }, type, weights, context));
	inputs.push_back(make_values({ h }, type, values.radial, context));

	const auto result = em::correlate_ctf_slices(
		inputs[0], inputs[1], inputs[2], inputs[3], inputs[4], inputs[5],
		inputs[6], inputs[7], inputs[8], window, make_optics(), pixel_size,
		context
	);
	const std::vector<const_array_ref> references(
		inputs.begin(), inputs.end()
	);
	correlated sums{
		std::vector<double>(h),
		cuda::measure_slice_correlation_distances(
			make_span(references), output, window, make_optics(), pixel_size
		)
	};
	REQUIRE( sums.distances.size() == h );
	const auto &summed = output == 0 ? result.first : result.second;
	const auto *data = get_host_data(const_array_ref(summed));
	for (std::size_t shell = 0; shell < h; ++shell)
	{
		sums.sums[shell] = type == numerical_type::float32
			? static_cast<double>(static_cast<const float*>(data)[shell])
			: static_cast<const double*>(data)[shell];
	}
	return sums;
}

const std::vector<em::gridding_window> windows = {
	em::gridding_window::nearest(),
	em::gridding_window::linear(),
	em::gridding_window::kaiser_bessel(2.0, 9.0),
};

} // anonymous namespace

TEST_CASE(
	"measure_slice_matching_distances should see the samples of an image "
	"the CPU reads",
	"[cuda][em][alignment]"
)
{
	// A NaN in one sample of the image makes the score NaN exactly when
	// the CPU reads the sample: then, and only then, the bound must say
	// that the score is not held, for each sample in turn. The weight of
	// a shell in the middle is 0, which the CPU still reads, and that of
	// the last shell, which it does not.
	const cuda::cuda_fixture fixture;
	const auto &context = fixture.get_cpu_context();
	for (const std::size_t n : { 7, 8 })
	{
		const auto h = n / 2 + 1;
		hypothesis values(n, 8);
		values.draw(11);
		values.radial[1] = 0.0;
		values.radial[h - 1] = 0.0;
		const auto finite = score(
			values, numerical_type::float32, windows[1], context
		);
		REQUIRE( std::isfinite(finite.score) );
		REQUIRE( std::isfinite(finite.distance) );

		std::size_t read_count = 0;
		for (std::size_t sample = 0; sample < n * h; ++sample)
		{
			auto poisoned = values;
			poisoned.image[2 * sample] =
				std::numeric_limits<double>::quiet_NaN();

			const auto result = score(
				poisoned, numerical_type::float32, windows[1], context
			);

			INFO( n << " " << sample );
			CHECK( std::isnan(result.score) == std::isinf(result.distance) );
			CHECK( (std::isnan(result.score) || result.score == finite.score) );
			read_count += std::isnan(result.score) ? 1 : 0;
		}
		// Some samples are read and some are not.
		CHECK( read_count > 0 );
		CHECK( read_count < n * h );
	}
}

TEST_CASE(
	"measure_slice_matching_distances should hold a score that is not "
	"scored to minus infinity",
	"[cuda][em][alignment]"
)
{
	const cuda::cuda_fixture fixture;
	const auto &context = fixture.get_cpu_context();
	hypothesis values(8, 8);
	values.draw(5);
	values.prior = -std::numeric_limits<double>::infinity();
	values.image[6] = std::numeric_limits<double>::quiet_NaN();
	values.volume[10] = std::numeric_limits<double>::infinity();

	for (const auto type : { numerical_type::float32, numerical_type::float64 })
	{
		const auto result = score(values, type, windows[1], context);

		CHECK( result.score == values.prior );
		CHECK( result.distance == 0.0 );
	}
}

TEST_CASE(
	"measure_slice_matching_distances should bound the score of samples "
	"that are 0 by the rounding of the score to add to",
	"[cuda][em][alignment]"
)
{
	const cuda::cuda_fixture fixture;
	const auto &context = fixture.get_cpu_context();
	const auto epsilon =
		static_cast<double>(std::numeric_limits<float>::epsilon());

	SECTION( "an image and a volume of zeros" )
	{
		hypothesis values(8, 8);
		values.prior = 0.75;

		for (const auto &window : windows)
		{
			const auto result =
				score(values, numerical_type::float32, window, context);

			CHECK( result.score == 0.75 );
			CHECK( result.distance <= 2.0 * epsilon );
		}
	}

	SECTION( "samples of 0 beside others that are not" )
	{
		// The slice is 0 where the image is not and the image is 0 where
		// the slice is not: no term is other than 0 but the powers of the
		// slice, which the bound sees as they are.
		hypothesis values(8, 8);
		values.prior = 0.75;
		// The image at k = (2, 0); the volume at k = (0, 1, 0), which the
		// identity reads for the sample k = (0, 1) alone.
		values.image[2 * 2] = 1.0;
		values.volume[2 * (8 / 2 + 1)] = 0.5;

		const auto result =
			score(values, numerical_type::float32, windows[0], context);
		const auto wide =
			score(values, numerical_type::float64, windows[0], context);

		// The power of the slice is taken off.
		CHECK( result.score < 0.75 );
		CHECK( std::isfinite(result.distance) );
		CHECK( result.distance > 0.0 );
		CHECK( result.distance < 100.0 * epsilon );
		CHECK( std::abs(result.score - wide.score) <= result.distance );
	}
}

TEST_CASE(
	"measure_slice_matching_distances should cover what single precision "
	"rounds, within a small part of the terms of the score",
	"[cuda][em][alignment]"
)
{
	// The score in double precision stands for the exact one: the single
	// one lies within the bound of it. The operands are within 1, so a
	// term is of the order of 1, and a slice adds about n^2 / 2 of them.
	const cuda::cuda_fixture fixture;
	const auto &context = fixture.get_cpu_context();
	for (const std::size_t n : { 7, 8, 16 })
	{
		for (const auto &window : windows)
		{
			for (unsigned seed = 0; seed < 4; ++seed)
			{
				hypothesis values(n, n + 1 + seed % 2);
				values.draw(20 + seed);

				const auto single =
					score(values, numerical_type::float32, window, context);
				const auto wide =
					score(values, numerical_type::float64, window, context);

				INFO( n << " " << seed );
				CHECK( std::abs(single.score - wide.score) <= single.distance );
				CHECK( wide.distance < 1e-8 * single.distance );
				CHECK( single.distance < 1e-3 * static_cast<double>(n * n) );
			}
		}
	}
}

TEST_CASE(
	"measure_slice_matching_distances should tell a score that lacks a "
	"sample from one that does not, in double precision",
	"[cuda][em][alignment]"
)
{
	// Without a sample of the image the score is the same, if the sample
	// is not read, or farther than the bound.
	const cuda::cuda_fixture fixture;
	const auto &context = fixture.get_cpu_context();
	const std::size_t n = 8;
	const auto h = n / 2 + 1;
	for (const auto &window : windows)
	{
		hypothesis values(n, 9);
		values.draw(31);
		const auto whole =
			score(values, numerical_type::float64, window, context);

		std::size_t told = 0;
		for (std::size_t sample = 0; sample < n * h; ++sample)
		{
			auto lacking = values;
			lacking.image[2 * sample] = 0.0;
			lacking.image[2 * sample + 1] = 0.0;

			const auto result =
				score(lacking, numerical_type::float64, window, context);

			INFO( sample );
			const auto gap = std::abs(result.score - whole.score);
			CHECK( (gap == 0.0 || gap > 1e3 * whole.distance) );
			told += gap > 0.0 ? 1 : 0;
		}
		// The samples of a slice of 8 the half spectrum holds.
		CHECK( told == 28 );
	}
}

TEST_CASE(
	"measure_slice_correlation_distances should see the samples of an "
	"image the CPU reads, at their shells",
	"[cuda][em][alignment]"
)
{
	// A NaN in one sample of the image makes a sum NaN exactly when the
	// CPU reads the sample, at its shell alone: then, and only then, the
	// bound of the shell must be infinite.
	const cuda::cuda_fixture fixture;
	const auto &context = fixture.get_cpu_context();
	const std::size_t n = 8;
	const auto h = n / 2 + 1;
	hypothesis values(n, 8);
	values.draw(11);
	values.radial[h - 1] = 0.0;
	const std::vector<double> shifts = { 0.5, -1.0, 2.0, 0.25 };
	const std::vector<double> weights = { 0.75, -0.5 };

	for (std::size_t output = 0; output < 2; ++output)
	{
		const auto finite = correlate(
			values, shifts, weights, output, numerical_type::float32,
			windows[1], context
		);
		std::size_t read_count = 0;
		for (std::size_t sample = 0; sample < n * h; ++sample)
		{
			auto poisoned = values;
			poisoned.image[2 * sample] =
				std::numeric_limits<double>::quiet_NaN();

			const auto result = correlate(
				poisoned, shifts, weights, output, numerical_type::float32,
				windows[1], context
			);

			bool read = false;
			for (std::size_t shell = 0; shell < h; ++shell)
			{
				read = read || std::isnan(result.sums[shell]);
				INFO( output << " " << sample << " " << shell );
				CHECK(
					std::isnan(result.sums[shell]) ==
					std::isinf(result.distances[shell])
				);
				CHECK(
					(
						std::isnan(result.sums[shell]) ||
						result.sums[shell] == finite.sums[shell]
					)
				);
			}
			read_count += read ? 1 : 0;
		}
		// The cross terms read the image, and the power does not.
		CHECK( (output == 0 ? read_count > 0 : read_count == 0) );
		CHECK( read_count < n * h );
	}
}

TEST_CASE(
	"measure_slice_correlation_distances should bound by the rounding of "
	"the accumulators the shells of hypotheses of weight 0",
	"[cuda][em][alignment]"
)
{
	const cuda::cuda_fixture fixture;
	const auto &context = fixture.get_cpu_context();
	hypothesis values(8, 8);
	values.draw(5);
	values.prior = 0.75;
	values.image[6] = std::numeric_limits<double>::quiet_NaN();
	const auto epsilon =
		static_cast<double>(std::numeric_limits<float>::epsilon());

	for (std::size_t output = 0; output < 2; ++output)
	{
		const auto result = correlate(
			values, { 1.0, 2.0 }, { 0.0 }, output, numerical_type::float32,
			windows[1], context
		);

		CHECK( result.sums[0] == 0.75 );
		CHECK( result.distances[0] <= 2.0 * epsilon );
		for (std::size_t shell = 1; shell < result.sums.size(); ++shell)
		{
			CHECK( result.sums[shell] == 0.0 );
			CHECK( result.distances[shell] == 0.0 );
		}
	}
}

TEST_CASE(
	"measure_slice_correlation_distances should cover what single "
	"precision rounds, within a small part of the terms of a shell",
	"[cuda][em][alignment]"
)
{
	// The sums in double precision stand for the exact ones: the single
	// ones lie within the bound of them, at every shell. Some shifts add
	// their factors in the real type first.
	const cuda::cuda_fixture fixture;
	const auto &context = fixture.get_cpu_context();
	const std::vector<double> shifts = { 0.5, -1.0, 2.0, 0.25, -3.0, 1.5 };
	const std::vector<double> weights = { 0.75, -0.5, 2.0 };
	for (const std::size_t n : { 7, 8, 16 })
	{
		for (const auto &window : windows)
		{
			for (unsigned seed = 0; seed < 3; ++seed)
			{
				hypothesis values(n, n + 1 + seed % 2);
				values.draw(20 + seed);

				for (std::size_t output = 0; output < 2; ++output)
				{
					const auto single = correlate(
						values, shifts, weights, output,
						numerical_type::float32, window, context
					);
					const auto wide = correlate(
						values, shifts, weights, output,
						numerical_type::float64, window, context
					);

					for (std::size_t shell = 0; shell < n / 2 + 1; ++shell)
					{
						INFO(
							n << " " << seed << " " << output << " " << shell
						);
						CHECK(
							std::abs(single.sums[shell] - wide.sums[shell]) <=
							single.distances[shell]
						);
						CHECK(
							wide.distances[shell] <=
							1e-8 * single.distances[shell]
						);
						CHECK(
							single.distances[shell] <
							1e-2 * static_cast<double>(n)
						);
					}
				}
			}
		}
	}
}

TEST_CASE(
	"measure_slice_correlation_distances should tell a shell that lacks a "
	"sample from one that does not, in double precision",
	"[cuda][em][alignment]"
)
{
	// Without a sample of the image the cross term of its shell is the
	// same, if the sample is not read, or farther than the bound.
	const cuda::cuda_fixture fixture;
	const auto &context = fixture.get_cpu_context();
	const std::size_t n = 8;
	const auto h = n / 2 + 1;
	const std::vector<double> shifts = { 0.5, -1.0, 2.0, 0.25 };
	const std::vector<double> weights = { 0.75, -0.5 };
	for (const auto &window : windows)
	{
		hypothesis values(n, 9);
		values.draw(31);
		const auto whole = correlate(
			values, shifts, weights, 0, numerical_type::float64, window,
			context
		);

		std::size_t told = 0;
		for (std::size_t sample = 0; sample < n * h; ++sample)
		{
			auto lacking = values;
			lacking.image[2 * sample] = 0.0;
			lacking.image[2 * sample + 1] = 0.0;

			const auto result = correlate(
				lacking, shifts, weights, 0, numerical_type::float64, window,
				context
			);

			std::size_t changed = 0;
			for (std::size_t shell = 0; shell < h; ++shell)
			{
				INFO( sample << " " << shell );
				const auto gap =
					std::abs(result.sums[shell] - whole.sums[shell]);
				CHECK( (gap == 0.0 || gap > 1e3 * whole.distances[shell]) );
				changed += gap > 0.0 ? 1 : 0;
			}
			// A sample is of one shell.
			CHECK( changed <= 1 );
			told += changed;
		}
		// The samples of a slice of 8 the half spectrum holds.
		CHECK( told == 28 );
	}
}
