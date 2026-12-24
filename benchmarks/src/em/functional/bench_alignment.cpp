// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "../../fixtures/benchmark_context.hpp"
#include "../../fixtures/make_array.hpp"
#include "../../fixtures/measure.hpp"

#include <rexlib/em/functional/alignment.hpp>

#include <rexlib/core/dispatch/execution_context.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/em/functional/optics.hpp>
#include <rexlib/em/ops/parameters/ctf_optics.hpp>
#include <rexlib/em/ops/parameters/gridding_window.hpp>

#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <limits>
#include <random>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

using namespace rexlib;

namespace
{

using extent_list_type = std::vector<std::size_t>;

const double matching_pixel_size = 1.5;

std::size_t count_values(const extent_list_type &extents)
{
	std::size_t result = 1;
	for (const auto extent : extents)
	{
		result *= extent;
	}
	return result;
}

/**
 * @brief Random complex values with parts in [-1, 1).
 */
array make_spectra(
	const execution_context &context,
	const extent_list_type &extents,
	unsigned seed
)
{
	std::mt19937 engine(seed);
	std::uniform_real_distribution<float> unit(-1.0F, 1.0F);
	std::vector<std::complex<float>> values(count_values(extents));
	for (auto &value : values)
	{
		value = std::complex<float>(unit(engine), unit(engine));
	}
	return make_array(context, extents, values);
}

/**
 * @brief Random real values in [lowest, highest).
 */
array make_values(
	const execution_context &context,
	const extent_list_type &extents,
	float lowest,
	float highest,
	unsigned seed
)
{
	std::mt19937 engine(seed);
	std::uniform_real_distribution<float> uniform(lowest, highest);
	std::vector<float> values(count_values(extents));
	for (auto &value : values)
	{
		value = uniform(engine);
	}
	return make_array(context, extents, values);
}

/**
 * @brief Transforms with uniformly drawn rotations and no translation.
 *
 * @param batch The batch extents of the transforms.
 */
array make_transforms(
	const execution_context &context,
	extent_list_type batch
)
{
	std::mt19937 engine(67);
	std::normal_distribution<double> normal;
	const auto transform_count = count_values(batch);
	std::vector<float> transforms;
	for (std::size_t b = 0; b < transform_count; ++b)
	{
		double w = normal(engine);
		double x = normal(engine);
		double y = normal(engine);
		double z = normal(engine);
		const auto norm = std::sqrt(w * w + x * x + y * y + z * z);
		w /= norm;
		x /= norm;
		y /= norm;
		z /= norm;
		const std::array<double, 12> rows = {{
			1 - 2 * (y * y + z * z), 2 * (x * y - w * z),
			2 * (x * z + w * y), 0,
			2 * (x * y + w * z), 1 - 2 * (x * x + z * z),
			2 * (y * z - w * x), 0,
			2 * (x * z - w * y), 2 * (y * z + w * x),
			1 - 2 * (x * x + y * y), 0
		}};
		for (const auto value : rows)
		{
			transforms.push_back(static_cast<float>(value));
		}
	}
	batch.push_back(3);
	batch.push_back(4);
	return make_array(context, batch, transforms);
}

/**
 * @brief CTF parameters with a defocus between 1 and 2.5 micrometres.
 *
 * @param batch The batch extents of the parameters.
 */
array make_ctf(const execution_context &context, extent_list_type batch)
{
	std::mt19937 engine(71);
	std::uniform_real_distribution<float> defocus(10000.0F, 25000.0F);
	std::uniform_real_distribution<float> angle(0.0F, 3.0F);
	std::vector<float> values;
	const auto element_count = count_values(batch);
	for (std::size_t b = 0; b < element_count; ++b)
	{
		values.push_back(defocus(engine));
		values.push_back(defocus(engine));
		values.push_back(angle(engine));
		values.push_back(0.0F);
	}
	batch.push_back(4);
	return make_array(context, batch, values);
}

/**
 * @brief Priors of 0, apart from a fraction of them at minus infinity.
 */
array make_priors(
	const execution_context &context,
	const extent_list_type &extents,
	double masked_fraction
)
{
	std::mt19937 engine(73);
	std::bernoulli_distribution is_masked(masked_fraction);
	std::vector<float> values(count_values(extents));
	for (auto &value : values)
	{
		value = is_masked(engine)
			? -std::numeric_limits<float>::infinity()
			: 0.0F;
	}
	return make_array(context, extents, values);
}

array make_unit_radial(const execution_context &context, std::size_t n)
{
	const auto h = n / 2 + 1;
	return make_array(context, { h }, std::vector<float>(h, 1.0F));
}

/**
 * @brief Match with a linear window, into a given output or a new one.
 */
array match_once(
	const execution_context &context,
	const std::array<const array*, 7> &operands,
	array *out
)
{
	return em::match_ctf_slices_likelihood(
		*operands[0],
		*operands[1],
		*operands[2],
		*operands[3],
		*operands[4],
		*operands[5],
		*operands[6],
		em::gridding_window::linear(),
		em::ctf_optics(300, 2.7, 0.1),
		matching_pixel_size,
		context,
		out
	);
}

/**
 * @brief Benchmark a matching into the same output.
 */
void benchmark_matching(
	const execution_context &context,
	const std::string &name,
	const std::array<const array*, 7> &operands
)
{
	array scores;
	measure(name, [&]
	{
		return match_once(context, operands, &scores);
	});
}

/**
 * @brief Benchmark matchings of the operands of a matching through the CTF:
 * without it, and with the images it gives as spectrum weights.
 */
void benchmark_transferred_matching(
	const execution_context &context,
	const std::string &name,
	std::size_t n,
	const std::array<const array*, 7> &operands
)
{
	const auto window = em::gridding_window::linear();
	array scores;
	measure("match_slices_likelihood, " + name, [&]
	{
		return em::match_slices_likelihood(
			*operands[0],
			*operands[1],
			*operands[2],
			*operands[3],
			*operands[4],
			*operands[6],
			window,
			context,
			&scores
		);
	});

	const auto weights = em::ctf_2d(
		*operands[5],
		n,
		em::ctf_optics(300, 2.7, 0.1),
		matching_pixel_size,
		context
	);
	array weighted_scores;
	measure("match_weighted_slices_likelihood, " + name, [&]
	{
		return em::match_weighted_slices_likelihood(
			*operands[0],
			*operands[1],
			*operands[2],
			*operands[3],
			*operands[4],
			weights,
			*operands[6],
			window,
			context,
			&weighted_scores
		);
	});
}

/**
 * @brief Weights in [0.5, 1.5), apart from a fraction of them at 0.
 */
array make_weights(
	const execution_context &context,
	const extent_list_type &extents,
	double zero_fraction
)
{
	std::mt19937 engine(79);
	std::bernoulli_distribution is_zero(zero_fraction);
	std::uniform_real_distribution<float> uniform(0.5F, 1.5F);
	std::vector<float> values(count_values(extents));
	for (auto &value : values)
	{
		value = is_zero(engine) ? 0.0F : uniform(engine);
	}
	return make_array(context, extents, values);
}

/**
 * @brief Sums of a value per shell, at 0.
 *
 * @param batch The batch extents of the sums.
 */
array make_shell_sums(
	const execution_context &context,
	extent_list_type batch,
	std::size_t n
)
{
	batch.push_back(n / 2 + 1);
	return make_array(
		context, batch, std::vector<float>(count_values(batch), 0.0F)
	);
}

/**
 * @brief Correlate with a linear window, into given outputs or new ones.
 */
std::pair<array, array> correlate_once(
	const execution_context &context,
	const std::array<const array*, 9> &operands,
	array *cross_out,
	array *power_out
)
{
	return em::correlate_ctf_slices(
		*operands[0],
		*operands[1],
		*operands[2],
		*operands[3],
		*operands[4],
		*operands[5],
		*operands[6],
		*operands[7],
		*operands[8],
		em::gridding_window::linear(),
		em::ctf_optics(300, 2.7, 0.1),
		matching_pixel_size,
		context,
		cross_out,
		power_out
	);
}

/**
 * @brief Benchmark a correlation into the same outputs.
 *
 * @param sum_batch The batch extents of the sums.
 * @param inputs The images, the volumes, the transforms, the shifts, the
 * CTF parameters, the weights and the radial weights.
 */
void benchmark_correlation(
	const execution_context &context,
	const std::string &name,
	const extent_list_type &sum_batch,
	std::size_t n,
	const std::array<const array*, 7> &inputs
)
{
	const auto cross = make_shell_sums(context, sum_batch, n);
	const auto power = make_shell_sums(context, sum_batch, n);
	const std::array<const array*, 9> operands = {{
		&cross,
		&power,
		inputs[0],
		inputs[1],
		inputs[2],
		inputs[3],
		inputs[4],
		inputs[5],
		inputs[6]
	}};
	std::pair<array, array> sums;
	measure(name, [&]() -> const std::pair<array, array>&
	{
		sums = correlate_once(context, operands, &sums.first, &sums.second);
		return sums;
	});
}

/**
 * @brief Benchmark a correlation with sums per image and with one pair of
 * sums.
 *
 * @param image_batch The batch extents of sums with a pair per image.
 * @param inputs The images, the volumes, the transforms, the shifts, the
 * CTF parameters, the weights and the radial weights.
 */
void benchmark_both_correlations(
	const execution_context &context,
	const std::string &name,
	const extent_list_type &image_batch,
	std::size_t n,
	const std::array<const array*, 7> &inputs
)
{
	benchmark_correlation(
		context, name + ", sums per image", image_batch, n, inputs
	);
	benchmark_correlation(
		context, name + ", one pair of sums", {}, n, inputs
	);
}

/**
 * @brief Benchmark correlations of the inputs of a correlation through the
 * CTF, into one pair of sums: without it, and with the images it gives as
 * spectrum weights.
 *
 * @param inputs The images, the volumes, the transforms, the shifts, the
 * CTF parameters, the weights and the radial weights.
 */
void benchmark_transferred_correlation(
	const execution_context &context,
	const std::string &name,
	std::size_t n,
	const std::array<const array*, 7> &inputs
)
{
	const auto window = em::gridding_window::linear();
	const auto cross = make_shell_sums(context, {}, n);
	const auto power = make_shell_sums(context, {}, n);
	std::pair<array, array> sums;
	measure(
		"correlate_slices, " + name,
		[&]() -> const std::pair<array, array>&
		{
			sums = em::correlate_slices(
				cross,
				power,
				*inputs[0],
				*inputs[1],
				*inputs[2],
				*inputs[3],
				*inputs[5],
				*inputs[6],
				window,
				context,
				&sums.first,
				&sums.second
			);
			return sums;
		}
	);

	const auto spectrum_weights = em::ctf_2d(
		*inputs[4],
		n,
		em::ctf_optics(300, 2.7, 0.1),
		matching_pixel_size,
		context
	);
	std::pair<array, array> weighted_sums;
	measure(
		"correlate_weighted_slices, " + name,
		[&]() -> const std::pair<array, array>&
		{
			weighted_sums = em::correlate_weighted_slices(
				cross,
				power,
				*inputs[0],
				*inputs[1],
				*inputs[2],
				*inputs[3],
				spectrum_weights,
				*inputs[5],
				*inputs[6],
				window,
				context,
				&weighted_sums.first,
				&weighted_sums.second
			);
			return weighted_sums;
		}
	);
}

/**
 * @brief The operands of a global search: every image against every
 * orientation of one volume padded twice, under every shift.
 */
class global_search
{
public:
	global_search(
		const execution_context &context,
		std::size_t n,
		std::size_t image_count,
		std::size_t orientation_count,
		std::size_t shift_count,
		double masked_fraction
	)
		: m_priors(
			make_priors(
				context,
				{ image_count, orientation_count, shift_count },
				masked_fraction
			)
		)
		, m_images(
			make_spectra(context, { image_count, 1, 1, n, n / 2 + 1 }, 61)
		)
		, m_volume(make_spectra(context, { 2 * n, 2 * n, n + 1 }, 62))
		, m_transforms(make_transforms(context, { orientation_count, 1 }))
		, m_shifts(make_values(context, { shift_count, 2 }, -3.0F, 3.0F, 63))
		, m_ctf(make_ctf(context, { image_count, 1, 1 }))
		, m_radial(make_unit_radial(context, n))
	{
	}

	std::array<const array*, 7> get_operands() const
	{
		return {{
			&m_priors,
			&m_images,
			&m_volume,
			&m_transforms,
			&m_shifts,
			&m_ctf,
			&m_radial
		}};
	}

private:
	array m_priors;
	array m_images;
	array m_volume;
	array m_transforms;
	array m_shifts;
	array m_ctf;
	array m_radial;
};

/**
 * @brief Benchmark the matching of particles of eight tilts each under 16
 * shifts, the tilts of a particle summed.
 */
void benchmark_tilt_series(
	std::size_t particle_count,
	std::size_t orientation_count,
	const char *name
)
{
	const auto context = make_benchmark_context();
	const std::size_t n = 64;
	const std::size_t tilt_count = 8;
	const std::size_t shift_count = 16;
	const auto priors = make_priors(
		context,
		{ particle_count, 1, orientation_count, shift_count },
		0.0
	);
	const auto images = make_spectra(
		context, { particle_count, tilt_count, 1, 1, n, n / 2 + 1 }, 61
	);
	const auto volume =
		make_spectra(context, { 2 * n, 2 * n, n + 1 }, 62);
	const auto transforms = make_transforms(
		context, { particle_count, tilt_count, orientation_count, 1 }
	);
	const auto shifts =
		make_values(context, { shift_count, 2 }, -3.0F, 3.0F, 63);
	const auto ctf =
		make_ctf(context, { particle_count, tilt_count, 1, 1 });
	const auto radial = make_unit_radial(context, n);

	benchmark_matching(
		context,
		name,
		{{ &priors, &images, &volume, &transforms, &shifts, &ctf, &radial }}
	);
}

} // anonymous namespace

TEST_CASE(
	"slice matching in a global search, with every hypothesis and with "
	"one in twenty",
	"[alignment]"
)
{
	const auto context = make_benchmark_context();
	for (const std::size_t n : { 64u, 128u })
	{
		for (const double masked_fraction : { 0.0, 0.95 })
		{
			const global_search search(
				context, n, 32, 256, 16, masked_fraction
			);

			std::ostringstream name;
			name << "match_ctf_slices_likelihood, n = " << n
				<< ", N = " << 2 * n << ", 32 images, 256 orientations, 16 shifts, "
				<< masked_fraction << " masked";
			benchmark_matching(
				context, name.str(), search.get_operands()
			);
		}
	}
}

TEST_CASE(
	"slice matching and correlation in a global search without a CTF and "
	"with spectrum weights",
	"[alignment]"
)
{
	const auto context = make_benchmark_context();
	const std::size_t n = 64;
	const global_search search(context, n, 32, 256, 16, 0.0);
	const auto matching = search.get_operands();
	const auto weights = make_weights(context, { 32, 256, 16 }, 0.0);
	const std::string name =
		"n = 64, N = 128, 32 images, 256 orientations, 16 shifts";

	benchmark_transferred_matching(context, name, n, matching);
	benchmark_transferred_correlation(
		context,
		name,
		n,
		{{
			matching[1],
			matching[2],
			matching[3],
			matching[4],
			matching[5],
			&weights,
			matching[6]
		}}
	);
}

TEST_CASE(
	"slice matching of many images against few orientations",
	"[alignment]"
)
{
	const auto context = make_benchmark_context();
	const global_search search(context, 64, 1024, 8, 16, 0.0);

	benchmark_matching(
		context,
		"match_ctf_slices_likelihood, n = 64, N = 128, 1024 images, 8 "
		"orientations, 16 shifts",
		search.get_operands()
	);
}

TEST_CASE(
	"slice matching of tilt series, the tilts of a particle summed",
	"[alignment]"
)
{
	benchmark_tilt_series(
		4,
		64,
		"match_ctf_slices_likelihood, n = 64, N = 128, 4 particles of 8 tilts, "
		"64 orientations, 16 shifts"
	);
	benchmark_tilt_series(
		1,
		16,
		"match_ctf_slices_likelihood, n = 64, N = 128, 1 particle of 8 tilts, "
		"16 orientations, 16 shifts"
	);
}

TEST_CASE(
	"slice matching with one shift per hypothesis",
	"[alignment]"
)
{
	const auto context = make_benchmark_context();
	const std::size_t n = 64;
	const std::size_t image_count = 32;
	const std::size_t orientation_count = 256;
	const auto priors = make_priors(
		context, { image_count, orientation_count }, 0.0
	);
	const auto images = make_spectra(
		context, { image_count, 1, n, n / 2 + 1 }, 61
	);
	const auto volume =
		make_spectra(context, { 2 * n, 2 * n, n + 1 }, 62);
	const auto transforms =
		make_transforms(context, { orientation_count });
	const auto shifts = make_values(
		context, { image_count, orientation_count, 2 }, -3.0F, 3.0F, 63
	);
	const auto ctf = make_ctf(context, { image_count, 1 });
	const auto radial = make_unit_radial(context, n);

	benchmark_matching(
		context,
		"match_ctf_slices_likelihood, n = 64, N = 128, 32 images, 256 "
		"orientations, a shift each",
		{{ &priors, &images, &volume, &transforms, &shifts, &ctf, &radial }}
	);
}

TEST_CASE(
	"slice matching of a fixed amount of work, one call per section",
	"[.slice_matching_fixed_work]"
)
{
	// One matching per section, which -c selects.
	const auto context = make_benchmark_context();
	for (const double masked_fraction : { 0.0, 0.95 })
	{
		DYNAMIC_SECTION(
			"match_ctf_slices_likelihood, n = 64, 8 images, 32 orientations, "
			"16 shifts, " << masked_fraction << " masked"
		)
		{
			const global_search search(
				context, 64, 8, 32, 16, masked_fraction
			);
			wait_for(match_once(context, search.get_operands(), nullptr));
		}
	}
}

TEST_CASE(
	"slice correlation in a global search, with every hypothesis",
	"[alignment]"
)
{
	const auto context = make_benchmark_context();
	const std::size_t n = 64;
	const global_search search(context, n, 32, 256, 16, 0.0);
	const auto matching = search.get_operands();
	const auto weights = make_weights(context, { 32, 256, 16 }, 0.0);

	benchmark_both_correlations(
		context,
		"correlate_ctf_slices, n = 64, N = 128, 32 images, "
		"256 orientations, 16 shifts",
		{ 32, 1, 1 },
		n,
		{{
			matching[1],
			matching[2],
			matching[3],
			matching[4],
			matching[5],
			&weights,
			matching[6]
		}}
	);
}

TEST_CASE(
	"slice correlation in a fine pass, with orientations of each image "
	"and one hypothesis in twenty",
	"[alignment]"
)
{
	const auto context = make_benchmark_context();
	const std::size_t n = 64;
	const std::size_t image_count = 256;
	const std::size_t orientation_count = 64;
	const std::size_t shift_count = 16;
	const auto images = make_spectra(
		context, { image_count, 1, 1, n, n / 2 + 1 }, 61
	);
	const auto volume =
		make_spectra(context, { 2 * n, 2 * n, n + 1 }, 62);
	const auto transforms = make_transforms(
		context, { image_count, orientation_count, 1 }
	);
	const auto shifts =
		make_values(context, { shift_count, 2 }, -3.0F, 3.0F, 63);
	const auto ctf = make_ctf(context, { image_count, 1, 1 });
	const auto weights = make_weights(
		context, { image_count, orientation_count, shift_count }, 0.95
	);
	const auto radial = make_unit_radial(context, n);

	benchmark_both_correlations(
		context,
		"correlate_ctf_slices, n = 64, N = 128, 256 images, "
		"64 orientations each, 16 shifts, 0.95 of the weights 0",
		{ image_count, 1, 1 },
		n,
		{{ &images, &volume, &transforms, &shifts, &ctf, &weights, &radial }}
	);
}

TEST_CASE(
	"slice correlation of tilt series, the tilts of a particle summed",
	"[alignment]"
)
{
	const auto context = make_benchmark_context();
	const std::size_t n = 64;
	const std::size_t particle_count = 4;
	const std::size_t tilt_count = 8;
	const std::size_t orientation_count = 64;
	const std::size_t shift_count = 16;
	const auto images = make_spectra(
		context, { particle_count, tilt_count, 1, 1, n, n / 2 + 1 }, 61
	);
	const auto volume =
		make_spectra(context, { 2 * n, 2 * n, n + 1 }, 62);
	const auto transforms = make_transforms(
		context, { particle_count, tilt_count, orientation_count, 1 }
	);
	const auto shifts =
		make_values(context, { shift_count, 2 }, -3.0F, 3.0F, 63);
	const auto ctf =
		make_ctf(context, { particle_count, tilt_count, 1, 1 });
	const auto weights = make_weights(
		context,
		{ particle_count, 1, orientation_count, shift_count },
		0.0
	);
	const auto radial = make_unit_radial(context, n);

	benchmark_both_correlations(
		context,
		"correlate_ctf_slices, n = 64, N = 128, 4 particles of 8 tilts, "
		"64 orientations, 16 shifts",
		{ particle_count, 1, 1, 1 },
		n,
		{{ &images, &volume, &transforms, &shifts, &ctf, &weights, &radial }}
	);
}

TEST_CASE(
	"slice correlation of a fixed amount of work, one call per section",
	"[.slice_correlation_fixed_work]"
)
{
	// One correlation per section, which -c selects.
	const auto context = make_benchmark_context();
	const std::size_t n = 64;
	for (const double zero_fraction : { 0.0, 0.95 })
	{
		DYNAMIC_SECTION(
			"correlate_ctf_slices, n = 64, 8 images, 32 orientations, "
			"16 shifts, " << zero_fraction << " of the weights 0"
		)
		{
			const global_search search(context, n, 8, 32, 16, 0.0);
			const auto matching = search.get_operands();
			const auto weights =
				make_weights(context, { 8, 32, 16 }, zero_fraction);
			const auto cross = make_shell_sums(context, { 8, 1, 1 }, n);
			const auto power = make_shell_sums(context, { 8, 1, 1 }, n);
			const auto sums = correlate_once(
				context,
				{{
					&cross,
					&power,
					matching[1],
					matching[2],
					matching[3],
					matching[4],
					matching[5],
					&weights,
					matching[6]
				}},
				nullptr,
				nullptr
			);
			wait_for(sums);
		}
	}
}
