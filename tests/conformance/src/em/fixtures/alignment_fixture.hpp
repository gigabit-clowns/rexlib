// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// The fixture of the alignment cases and its helpers, shared by the
// conformance suite and the CPU's cases in the integration suite.

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <rexlib/em/functional/alignment.hpp>

#include "../../fixtures/conformance_fixture.hpp"

#include <rexlib/core/hardware/memory_resource_affinity.hpp>
#include <rexlib/core/layout/dynamic_subscript.hpp>
#include <rexlib/core/layout/slice.hpp>
#include <rexlib/core/layout/subscript_tags.hpp>
#include <rexlib/core/numerical/numerical_type_traits.hpp>
#include <rexlib/em/functional/optics.hpp>
#include <rexlib/em/functional/projection.hpp>
#include <rexlib/em/functional/reconstruction.hpp>
#include <rexlib/functional/creation.hpp>
#include <rexlib/functional/fourier.hpp>
#include <rexlib/functional/reshaping.hpp>
#include <rexlib/functional/view.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <limits>
#include <numeric>
#include <random>
#include <stdexcept>
#include <utility>
#include <vector>

namespace rexlib
{
namespace test
{
namespace alignment_cases
{

using extent_list_type = std::vector<std::size_t>;
using complex_type = std::complex<double>;
using complex_list_type = std::vector<complex_type>;
using count_list_type = std::array<std::size_t, 4>;

const double case_pixel_size = 1.5;
const double minus_infinity = -std::numeric_limits<double>::infinity();

/**
 * @brief A matrix that rotates, shears and scales its axes unevenly.
 */
const std::array<double, 9> skewed_matrix = {{
	0.62, -0.71, 0.48,
	0.55, 0.83, -0.21,
	-0.37, 0.12, 0.94
}};

inline em::ctf_optics make_optics()
{
	return em::ctf_optics(300, 2.7, 0.1);
}

inline std::size_t count_of(const extent_list_type &extents)
{
	std::size_t result = 1;
	for (const auto extent : extents)
	{
		result *= extent;
	}
	return result;
}

inline std::vector<double> make_values(std::size_t value_count, unsigned seed)
{
	std::mt19937 engine(seed);
	std::uniform_real_distribution<double> unit(-1.0, 1.0);
	std::vector<double> result(value_count);
	for (auto &value : result)
	{
		value = unit(engine);
	}
	return result;
}

/**
 * @brief The signed frequency of an index of an axis of n samples.
 */
inline std::ptrdiff_t frequency_of(std::size_t position, std::size_t n)
{
	return position < (n + 1) / 2
		? static_cast<std::ptrdiff_t>(position)
		: static_cast<std::ptrdiff_t>(position) -
			static_cast<std::ptrdiff_t>(n);
}

inline std::size_t shell_of(std::ptrdiff_t k_x, std::ptrdiff_t k_y)
{
	const auto radius = std::sqrt(static_cast<double>(k_x * k_x + k_y * k_y));
	return static_cast<std::size_t>(std::floor(radius + 0.5));
}

/**
 * @brief Whether extract_slices writes the frequency of an element of a
 * slice of extent n.
 */
inline bool is_extracted(std::ptrdiff_t k_x, std::ptrdiff_t k_y, std::size_t n)
{
	const auto half = static_cast<std::ptrdiff_t>(n / 2);
	if (n % 2 == 0 && (k_x == half || std::abs(k_y) == half))
	{
		return false;
	}

	return shell_of(k_x, k_y) <= n / 2;
}

/**
 * @brief The operands of a search, in double precision: every image
 * against every volume, transform and shift.
 *
 * With I images, K volumes, R transforms and S shifts, the scores have the
 * batch axes (I, K, R, S), the images and the CTF parameters (I, 1, 1, 1),
 * the volumes (K, 1, 1), the transforms (R, 1) and the shifts (S). The
 * radial weights have none. The images and the volumes are held in real
 * space.
 */
class search_case
{
public:
	/**
	 * @param extent The extent n of an image.
	 * @param volume_extent The extent N of a volume.
	 * @param counts The numbers I, K, R and S.
	 * @param seed The seed of the random values.
	 */
	search_case(
		std::size_t extent,
		std::size_t volume_extent,
		const count_list_type &counts,
		unsigned seed
	)
		: m_extent(extent)
		, m_volume_extent(volume_extent)
		, m_counts(counts)
		, m_scores(
			make_values(counts[0] * counts[1] * counts[2] * counts[3], seed)
		)
		, m_images(make_values(counts[0] * extent * extent, seed + 1))
		, m_volumes(
			make_values(
				counts[1] * volume_extent * volume_extent * volume_extent,
				seed + 2
			)
		)
		, m_radial(extent / 2 + 1, 1.0)
	{
		for (std::size_t r = 0; r < counts[2]; ++r)
		{
			const auto step = static_cast<double>(r);
			auto matrix = skewed_matrix;
			matrix[0] += 0.07 * step;
			matrix[5] -= 0.05 * step;
			matrix[7] += 0.11 * step;
			m_transforms.insert(
				m_transforms.end(),
				{
					matrix[0], matrix[1], matrix[2], 0.4 + 0.3 * step,
					matrix[3], matrix[4], matrix[5], -0.6 + 0.2 * step,
					matrix[6], matrix[7], matrix[8], 0.0
				}
			);
		}
		for (std::size_t s = 0; s < counts[3]; ++s)
		{
			const auto step = static_cast<double>(s);
			m_shifts.push_back(0.75 * step - 0.5);
			m_shifts.push_back(1.1 - 0.6 * step);
		}
		for (std::size_t i = 0; i < counts[0]; ++i)
		{
			const auto step = static_cast<double>(i);
			m_ctf.insert(
				m_ctf.end(),
				{
					12000 + 2500 * step,
					11000 + 2200 * step,
					0.3 + 0.2 * step,
					0.1 * step
				}
			);
		}
	}

	void set_scores(std::vector<double> scores)
	{
		m_scores = std::move(scores);
	}

	void set_radial(std::vector<double> radial)
	{
		m_radial = std::move(radial);
	}

	/**
	 * @brief Make every voxel of a volume not a number.
	 */
	void poison_volume(std::size_t position)
	{
		const auto voxel_count =
			m_volume_extent * m_volume_extent * m_volume_extent;
		std::fill_n(
			m_volumes.begin() +
				static_cast<std::ptrdiff_t>(position * voxel_count),
			voxel_count,
			std::numeric_limits<double>::quiet_NaN()
		);
	}

	std::size_t get_extent() const { return m_extent; }
	std::size_t get_volume_extent() const { return m_volume_extent; }
	const count_list_type& get_counts() const { return m_counts; }
	std::size_t get_score_count() const { return m_scores.size(); }
	const std::vector<double>& get_scores() const { return m_scores; }
	const std::vector<double>& get_images() const { return m_images; }
	const std::vector<double>& get_volumes() const { return m_volumes; }
	const std::vector<double>& get_transforms() const { return m_transforms; }
	const std::vector<double>& get_shifts() const { return m_shifts; }
	const std::vector<double>& get_ctf() const { return m_ctf; }
	const std::vector<double>& get_radial() const { return m_radial; }

	/**
	 * @brief The transforms with every shift added to their translation,
	 * (R, S, 3, 4) row-major.
	 */
	std::vector<double> make_moved_transforms() const
	{
		std::vector<double> result;
		for (std::size_t r = 0; r < m_counts[2]; ++r)
		for (std::size_t s = 0; s < m_counts[3]; ++s)
		{
			const auto first =
				m_transforms.begin() + static_cast<std::ptrdiff_t>(12 * r);
			std::vector<double> moved(first, first + 12);
			moved[3] += m_shifts[2 * s];
			moved[7] += m_shifts[2 * s + 1];
			result.insert(result.end(), moved.begin(), moved.end());
		}
		return result;
	}

private:
	std::size_t m_extent;
	std::size_t m_volume_extent;
	count_list_type m_counts;
	std::vector<double> m_scores;
	std::vector<double> m_images;
	std::vector<double> m_volumes;
	std::vector<double> m_transforms;
	std::vector<double> m_shifts;
	std::vector<double> m_ctf;
	std::vector<double> m_radial;
};

/**
 * @brief Radial weights with a shell of weight 0 and none on the last
 * shell.
 */
inline std::vector<double> make_cut_radial(std::size_t n)
{
	const auto h = n / 2 + 1;
	std::vector<double> result(h);
	for (std::size_t shell = 0; shell < h; ++shell)
	{
		result[shell] = 0.5 + 0.2 * static_cast<double>(shell);
	}
	result[1] = 0.0;
	result[h - 1] = 0.0;
	return result;
}

/**
 * @brief The spectra a reference of a search is computed from, in double
 * precision.
 *
 * With I images, K volumes, R transforms, S shifts and n the extent of an
 * image, the slices are laid out (K, R, S, n, n / 2 + 1), and the transfer
 * and the images (I, n, n / 2 + 1).
 */
class search_spectra
{
public:
	search_spectra(
		complex_list_type slices,
		std::vector<double> transfer,
		complex_list_type images
	)
		: m_slices(std::move(slices))
		, m_transfer(std::move(transfer))
		, m_images(std::move(images))
	{
	}

	const complex_list_type& get_slices() const { return m_slices; }
	const std::vector<double>& get_transfer() const { return m_transfer; }
	const complex_list_type& get_images() const { return m_images; }

	/**
	 * @brief Replace what every slice is multiplied by for an image.
	 */
	void set_transfer(std::vector<double> transfer)
	{
		m_transfer = std::move(transfer);
	}

private:
	complex_list_type m_slices;
	std::vector<double> m_transfer;
	complex_list_type m_images;
};

/**
 * @brief Sums per shell: the cross sums, the power sums, and for each the
 * sum of the magnitudes of the terms added to it.
 *
 * Each list holds the n / 2 + 1 shells of an element after those of the
 * element before.
 */
class shell_sum_table
{
public:
	shell_sum_table(std::size_t element_count, std::size_t shell_count)
		: m_cross(element_count * shell_count, 0.0)
		, m_power(element_count * shell_count, 0.0)
		, m_cross_magnitudes(element_count * shell_count, 0.0)
		, m_power_magnitudes(element_count * shell_count, 0.0)
	{
	}

	std::vector<double>& get_cross() { return m_cross; }
	const std::vector<double>& get_cross() const { return m_cross; }
	std::vector<double>& get_power() { return m_power; }
	const std::vector<double>& get_power() const { return m_power; }
	std::vector<double>& get_cross_magnitudes()
	{
		return m_cross_magnitudes;
	}
	const std::vector<double>& get_cross_magnitudes() const
	{
		return m_cross_magnitudes;
	}
	std::vector<double>& get_power_magnitudes()
	{
		return m_power_magnitudes;
	}
	const std::vector<double>& get_power_magnitudes() const
	{
		return m_power_magnitudes;
	}

private:
	std::vector<double> m_cross;
	std::vector<double> m_power;
	std::vector<double> m_cross_magnitudes;
	std::vector<double> m_power_magnitudes;
};

/**
 * @brief Values in [-1, 1) that single precision holds exactly.
 */
inline std::vector<double> make_single_values(
	std::size_t value_count,
	unsigned seed
)
{
	auto result = make_values(value_count, seed);
	for (auto &value : result)
	{
		value = static_cast<double>(static_cast<float>(value));
	}
	return result;
}

/**
 * @brief Weights of every element of the half spectra of the images of a
 * search, of either sign, (I, n, n / 2 + 1).
 */
inline std::vector<double> make_spectrum_weights(
	const search_case &data,
	unsigned seed
)
{
	const auto n = data.get_extent();
	return make_values(data.get_counts()[0] * n * (n / 2 + 1), seed);
}

class alignment_fixture
	: public conformance_fixture
{
protected:
	template <typename T>
	array make_array(
		const extent_list_type &extents,
		const std::vector<double> &values
	) const
	{
		std::vector<T> elements;
		elements.reserve(values.size());
		for (const auto &value : values)
		{
			elements.push_back(static_cast<T>(value));
		}
		if (values.empty())
		{
			// A case that needs only the operand's shape gives no values.
			elements.resize(count_of(extents));
		}
		return rexlib::upload(
			context,
			make_descriptor(extents, numerical_type_of<T>::value),
			elements
		);
	}

	template <typename T>
	array make_complex_array(
		const extent_list_type &extents,
		const complex_list_type &values
	) const
	{
		std::vector<std::complex<T>> elements;
		elements.reserve(values.size());
		for (const auto &value : values)
		{
			elements.push_back(std::complex<T>(value));
		}
		if (values.empty())
		{
			// A case that needs only the operand's shape gives no values.
			elements.resize(count_of(extents));
		}
		return rexlib::upload(
			context,
			make_descriptor(
				extents,
				numerical_type_of<std::complex<T>>::value
			),
			elements
		);
	}

	template <typename T>
	std::vector<double> read_real(const array &values) const
	{
		const auto host = download<T>(values);
		return std::vector<double>(host.begin(), host.end());
	}

	template <typename T>
	complex_list_type read_complex(const array &values) const
	{
		const auto host = download<std::complex<T>>(values);
		return complex_list_type(host.begin(), host.end());
	}

	/**
	 * @brief Make the seven inputs of a search, in the order of the
	 * operation.
	 */
	template <typename T>
	std::vector<array> make_inputs(const search_case &data) const
	{
		const auto n = data.get_extent();
		const auto big = data.get_volume_extent();
		const auto &counts = data.get_counts();
		std::vector<array> inputs;
		inputs.push_back(
			make_array<T>(
				{ counts[0], counts[1], counts[2], counts[3] },
				data.get_scores()
			)
		);
		inputs.push_back(
			rfft2(
				make_array<T>({ counts[0], 1, 1, 1, n, n }, data.get_images()),
				context
			)
		);
		inputs.push_back(
			rfft3(
				make_array<T>(
					{ counts[1], 1, 1, big, big, big },
					data.get_volumes()
				),
				context
			)
		);
		inputs.push_back(
			make_array<T>({ counts[2], 1, 3, 4 }, data.get_transforms())
		);
		inputs.push_back(make_array<T>({ counts[3], 2 }, data.get_shifts()));
		inputs.push_back(
			make_array<T>({ counts[0], 1, 1, 1, 4 }, data.get_ctf())
		);
		inputs.push_back(make_array<T>({ n / 2 + 1 }, data.get_radial()));
		return inputs;
	}

	array match(
		const std::vector<array> &inputs,
		const em::gridding_window &window,
		array *out = nullptr
	) const
	{
		return em::match_ctf_slices_likelihood(
			inputs[0],
			inputs[1],
			inputs[2],
			inputs[3],
			inputs[4],
			inputs[5],
			inputs[6],
			window,
			make_optics(),
			case_pixel_size,
			context,
			out
		);
	}

	/**
	 * @brief Match the inputs of a search without the CTF parameters among
	 * them.
	 */
	array match_plain(
		const std::vector<array> &inputs,
		const em::gridding_window &window,
		array *out = nullptr
	) const
	{
		return em::match_slices_likelihood(
			inputs[0],
			inputs[1],
			inputs[2],
			inputs[3],
			inputs[4],
			inputs[6],
			window,
			context,
			out
		);
	}

	/**
	 * @brief Match the inputs of a search with spectrum weights in place of
	 * the CTF parameters among them.
	 */
	array match_weighted(
		const std::vector<array> &inputs,
		const array &spectrum_weights,
		const em::gridding_window &window,
		array *out = nullptr
	) const
	{
		return em::match_weighted_slices_likelihood(
			inputs[0],
			inputs[1],
			inputs[2],
			inputs[3],
			inputs[4],
			spectrum_weights,
			inputs[6],
			window,
			context,
			out
		);
	}

	template <typename T>
	std::vector<double> match_case(
		const search_case &data,
		const em::gridding_window &window
	) const
	{
		return read_real<T>(match(make_inputs<T>(data), window));
	}

	/**
	 * @brief The slices of extract_slices, the transfer of ctf_2d and the
	 * images of a search, in double precision.
	 *
	 * A slice is extracted for the transform with the shift added to its
	 * translation, with a weight of 1 on every shell.
	 */
	search_spectra read_spectra(
		const search_case &data,
		const em::gridding_window &window
	) const
	{
		const auto n = data.get_extent();
		const auto h = n / 2 + 1;
		const auto &counts = data.get_counts();
		const auto inputs = make_inputs<double>(data);
		auto slices = read_complex<double>(
			em::extract_slices(
				inputs[2],
				make_array<double>(
					{ counts[2], counts[3], 3, 4 },
					data.make_moved_transforms()
				),
				make_array<double>({ h }, std::vector<double>(h, 1.0)),
				n,
				window,
				context
			)
		);
		auto transfer = read_real<double>(
			em::ctf_2d(
				make_array<double>({ counts[0], 4 }, data.get_ctf()),
				n,
				make_optics(),
				case_pixel_size,
				context
			)
		);
		auto images = read_complex<double>(inputs[1]);
		REQUIRE( slices.size() == counts[1] * counts[2] * counts[3] * n * h );
		REQUIRE( transfer.size() == counts[0] * n * h );
		REQUIRE( images.size() == counts[0] * n * h );
		return search_spectra(
			std::move(slices), std::move(transfer), std::move(images)
		);
	}

	/**
	 * @brief The scores of a search from extract_slices and ctf_2d, in
	 * double precision.
	 *
	 * A slice is extracted for the transform with the shift added to its
	 * translation, with a weight of 1 on every shell.
	 *
	 * @return The scores, and for each the sum of the magnitudes of the
	 * terms added to it.
	 */
	std::pair<std::vector<double>, std::vector<double>> compute_reference(
		const search_case &data,
		const em::gridding_window &window
	) const
	{
		return compute_reference(data, read_spectra(data, window));
	}

	/**
	 * @brief The scores of a search from its spectra, in double precision.
	 *
	 * @return The scores, and for each the sum of the magnitudes of the
	 * terms added to it.
	 */
	std::pair<std::vector<double>, std::vector<double>> compute_reference(
		const search_case &data,
		const search_spectra &spectra
	) const
	{
		const auto n = data.get_extent();
		const auto h = n / 2 + 1;
		const auto &counts = data.get_counts();
		const auto &slices = spectra.get_slices();
		const auto &transfer = spectra.get_transfer();
		const auto &images = spectra.get_images();

		std::vector<double> scores = data.get_scores();
		std::vector<double> magnitudes(scores.size(), 0.0);
		std::size_t element = 0;
		for (std::size_t i = 0; i < counts[0]; ++i)
		for (std::size_t k = 0; k < counts[1]; ++k)
		for (std::size_t r = 0; r < counts[2]; ++r)
		for (std::size_t s = 0; s < counts[3]; ++s)
		{
			const auto slice_first =
				((k * counts[2] + r) * counts[3] + s) * n * h;
			double sum = 0.0;
			for (std::size_t row = 0; row < n; ++row)
			for (std::size_t column = 0; column < h; ++column)
			{
				const auto k_x = static_cast<std::ptrdiff_t>(column);
				const auto k_y = frequency_of(row, n);
				if (!is_extracted(k_x, k_y, n))
				{
					continue;
				}

				const auto position = row * h + column;
				const auto weight =
					(column == 0 ? 1.0 : 2.0) *
					data.get_radial()[shell_of(k_x, k_y)];
				const auto projection =
					transfer[i * n * h + position] *
					slices[slice_first + position];
				const auto sample = images[i * n * h + position];
				sum += weight * (
					2.0 * std::real(std::conj(projection) * sample) -
					std::norm(projection)
				);
				magnitudes[element] += std::abs(weight) * (
					2.0 * std::abs(projection) * std::abs(sample) +
					std::norm(projection)
				);
			}
			scores[element] += sum;
			++element;
		}
		return { scores, magnitudes };
	}

	/**
	 * @brief The largest difference between scores and their reference,
	 * relative to one plus the magnitude of the terms of each.
	 */
	double measure_gap(
		const std::vector<double> &scores,
		const std::pair<std::vector<double>, std::vector<double>> &reference
	) const
	{
		REQUIRE( scores.size() == reference.first.size() );
		double gap = 0.0;
		for (std::size_t i = 0; i < scores.size(); ++i)
		{
			gap = std::max(
				gap,
				std::abs(scores[i] - reference.first[i]) /
					(1.0 + reference.second[i])
			);
		}
		return gap;
	}

	/**
	 * @brief Make the nine inputs of the correlation of a search, in the
	 * order of the operation.
	 *
	 * The weights of the hypotheses are the scores of the search, with
	 * the batch axes (I, K, R, S).
	 *
	 * @param data The search.
	 * @param batch The batch extents of the two accumulators.
	 * @param start What the accumulators hold, the cross sums and then
	 * the power sums.
	 */
	template <typename T>
	std::vector<array> make_correlation_inputs(
		const search_case &data,
		const extent_list_type &batch,
		const std::pair<std::vector<double>, std::vector<double>> &start
	) const
	{
		auto matching = make_inputs<T>(data);
		auto extents = batch;
		extents.push_back(data.get_extent() / 2 + 1);
		std::vector<array> inputs;
		inputs.push_back(make_array<T>(extents, start.first));
		inputs.push_back(make_array<T>(extents, start.second));
		for (std::size_t i = 1; i + 1 < matching.size(); ++i)
		{
			inputs.push_back(std::move(matching[i]));
		}
		inputs.push_back(std::move(matching.front()));
		inputs.push_back(std::move(matching.back()));
		return inputs;
	}

	std::pair<array, array> correlate(
		const std::vector<array> &inputs,
		const em::gridding_window &window,
		array *cross_out = nullptr,
		array *power_out = nullptr
	) const
	{
		return em::correlate_ctf_slices(
			inputs[0],
			inputs[1],
			inputs[2],
			inputs[3],
			inputs[4],
			inputs[5],
			inputs[6],
			inputs[7],
			inputs[8],
			window,
			make_optics(),
			case_pixel_size,
			context,
			cross_out,
			power_out
		);
	}

	/**
	 * @brief Correlate the inputs of a correlation without the CTF
	 * parameters among them.
	 */
	std::pair<array, array> correlate_plain(
		const std::vector<array> &inputs,
		const em::gridding_window &window,
		array *cross_out = nullptr,
		array *power_out = nullptr
	) const
	{
		return em::correlate_slices(
			inputs[0],
			inputs[1],
			inputs[2],
			inputs[3],
			inputs[4],
			inputs[5],
			inputs[7],
			inputs[8],
			window,
			context,
			cross_out,
			power_out
		);
	}

	/**
	 * @brief Correlate the inputs of a correlation with spectrum weights in
	 * place of the CTF parameters among them.
	 */
	std::pair<array, array> correlate_weighted(
		const std::vector<array> &inputs,
		const array &spectrum_weights,
		const em::gridding_window &window,
		array *cross_out = nullptr,
		array *power_out = nullptr
	) const
	{
		return em::correlate_weighted_slices(
			inputs[0],
			inputs[1],
			inputs[2],
			inputs[3],
			inputs[4],
			inputs[5],
			spectrum_weights,
			inputs[7],
			inputs[8],
			window,
			context,
			cross_out,
			power_out
		);
	}

	template <typename T>
	std::pair<std::vector<double>, std::vector<double>> read_sums(
		const std::pair<array, array> &sums
	) const
	{
		return { read_real<T>(sums.first), read_real<T>(sums.second) };
	}

	/**
	 * @brief Correlate a search into new outputs.
	 *
	 * @return The cross sums and the power sums.
	 */
	template <typename T>
	std::pair<std::vector<double>, std::vector<double>> correlate_case(
		const search_case &data,
		const extent_list_type &batch,
		const std::pair<std::vector<double>, std::vector<double>> &start,
		const em::gridding_window &window
	) const
	{
		return read_sums<T>(
			correlate(make_correlation_inputs<T>(data, batch, start), window)
		);
	}

	/**
	 * @brief What the accumulators of some elements start with: values
	 * that single precision holds exactly.
	 */
	std::pair<std::vector<double>, std::vector<double>> make_start(
		const search_case &data,
		std::size_t element_count,
		unsigned seed
	) const
	{
		const auto value_count = element_count * (data.get_extent() / 2 + 1);
		return {
			make_single_values(value_count, seed),
			make_single_values(value_count, seed + 1)
		};
	}

	/**
	 * @brief The shell sums of every hypothesis of a search under a
	 * weight of 1, from extract_slices and ctf_2d, in double precision.
	 *
	 * The elements are the hypotheses, in the order (I, K, R, S).
	 */
	shell_sum_table compute_shell_terms(
		const search_case &data,
		const em::gridding_window &window
	) const
	{
		return compute_shell_terms(data, read_spectra(data, window));
	}

	/**
	 * @brief The shell sums of every hypothesis of a search under a
	 * weight of 1, from its spectra, in double precision.
	 *
	 * The elements are the hypotheses, in the order (I, K, R, S).
	 */
	shell_sum_table compute_shell_terms(
		const search_case &data,
		const search_spectra &spectra
	) const
	{
		const auto n = data.get_extent();
		const auto h = n / 2 + 1;
		const auto &counts = data.get_counts();
		const auto &slices = spectra.get_slices();
		const auto &transfer = spectra.get_transfer();
		const auto &images = spectra.get_images();

		shell_sum_table terms(data.get_score_count(), h);
		std::size_t element = 0;
		for (std::size_t i = 0; i < counts[0]; ++i)
		for (std::size_t k = 0; k < counts[1]; ++k)
		for (std::size_t r = 0; r < counts[2]; ++r)
		for (std::size_t s = 0; s < counts[3]; ++s)
		{
			const auto slice_first =
				((k * counts[2] + r) * counts[3] + s) * n * h;
			for (std::size_t row = 0; row < n; ++row)
			for (std::size_t column = 0; column < h; ++column)
			{
				const auto k_x = static_cast<std::ptrdiff_t>(column);
				const auto k_y = frequency_of(row, n);
				if (!is_extracted(k_x, k_y, n))
				{
					continue;
				}

				const auto position = row * h + column;
				const auto shell = shell_of(k_x, k_y);
				const auto weight =
					(column == 0 ? 1.0 : 2.0) * data.get_radial()[shell];
				const auto projection =
					transfer[i * n * h + position] *
					slices[slice_first + position];
				const auto sample = images[i * n * h + position];
				const auto place = element * h + shell;
				terms.get_cross()[place] +=
					weight * std::real(std::conj(projection) * sample);
				terms.get_power()[place] += weight * std::norm(projection);
				terms.get_cross_magnitudes()[place] +=
					std::abs(weight) * std::abs(projection) * std::abs(sample);
				terms.get_power_magnitudes()[place] +=
					std::abs(weight) * std::norm(projection);
			}
			++element;
		}
		return terms;
	}

	/**
	 * @brief The sums the contract states for accumulators that keep
	 * some of the batch axes of a search.
	 *
	 * @param data The search, whose scores are the weights.
	 * @param terms The shell sums of every hypothesis under a weight of
	 * 1.
	 * @param kept Whether the accumulators keep the axes of the images,
	 * the volumes, the transforms and the shifts.
	 * @param start What the accumulators hold.
	 */
	shell_sum_table sum_terms(
		const search_case &data,
		const shell_sum_table &terms,
		const std::array<bool, 4> &kept,
		const std::pair<std::vector<double>, std::vector<double>> &start
	) const
	{
		const auto h = data.get_extent() / 2 + 1;
		const auto &counts = data.get_counts();
		const auto &weights = data.get_scores();
		shell_sum_table result(start.first.size() / h, h);
		result.get_cross() = start.first;
		result.get_power() = start.second;

		std::size_t element = 0;
		for (std::size_t i = 0; i < counts[0]; ++i)
		for (std::size_t k = 0; k < counts[1]; ++k)
		for (std::size_t r = 0; r < counts[2]; ++r)
		for (std::size_t s = 0; s < counts[3]; ++s)
		{
			const std::array<std::size_t, 4> position = {{ i, k, r, s }};
			std::size_t target = 0;
			for (std::size_t axis = 0; axis < 4; ++axis)
			{
				if (kept[axis])
				{
					target = target * counts[axis] + position[axis];
				}
			}

			for (std::size_t shell = 0; shell < h; ++shell)
			{
				const auto from = element * h + shell;
				const auto to = target * h + shell;
				const auto weight = weights[element];
				result.get_cross()[to] += weight * terms.get_cross()[from];
				result.get_power()[to] += weight * terms.get_power()[from];
				result.get_cross_magnitudes()[to] +=
					std::abs(weight) * terms.get_cross_magnitudes()[from];
				result.get_power_magnitudes()[to] +=
					std::abs(weight) * terms.get_power_magnitudes()[from];
			}
			++element;
		}
		return result;
	}

	/**
	 * @brief The largest difference between shell sums and their
	 * reference, relative to one plus the magnitude of the terms of each.
	 */
	double measure_shell_gap(
		const std::pair<std::vector<double>, std::vector<double>> &sums,
		const shell_sum_table &reference
	) const
	{
		REQUIRE( sums.first.size() == reference.get_cross().size() );
		REQUIRE( sums.second.size() == reference.get_power().size() );
		double gap = 0.0;
		for (std::size_t i = 0; i < sums.first.size(); ++i)
		{
			gap = std::max(
				gap,
				std::abs(sums.first[i] - reference.get_cross()[i]) /
					(1.0 + reference.get_cross_magnitudes()[i])
			);
			gap = std::max(
				gap,
				std::abs(sums.second[i] - reference.get_power()[i]) /
					(1.0 + reference.get_power_magnitudes()[i])
			);
		}
		return gap;
	}
};

} // namespace alignment_cases
} // namespace test
} // namespace rexlib
