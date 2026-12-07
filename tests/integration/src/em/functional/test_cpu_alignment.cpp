// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <rexlib/em/functional/alignment.hpp>

#include "../../functional/fixtures/cpu_execution_context_fixture.hpp"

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

using namespace rexlib;

namespace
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

em::ctf_optics make_optics()
{
	return em::ctf_optics(300, 2.7, 0.1);
}

std::size_t count_of(const extent_list_type &extents)
{
	std::size_t result = 1;
	for (const auto extent : extents)
	{
		result *= extent;
	}
	return result;
}

std::vector<double> make_values(std::size_t value_count, unsigned seed)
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
std::ptrdiff_t frequency_of(std::size_t position, std::size_t n)
{
	return position < (n + 1) / 2
		? static_cast<std::ptrdiff_t>(position)
		: static_cast<std::ptrdiff_t>(position) -
			static_cast<std::ptrdiff_t>(n);
}

std::size_t shell_of(std::ptrdiff_t k_x, std::ptrdiff_t k_y)
{
	const auto radius = std::sqrt(static_cast<double>(k_x * k_x + k_y * k_y));
	return static_cast<std::size_t>(std::floor(radius + 0.5));
}

/**
 * @brief Whether extract_slices writes the frequency of an element of a
 * slice of extent n.
 */
bool is_extracted(std::ptrdiff_t k_x, std::ptrdiff_t k_y, std::size_t n)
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
std::vector<double> make_cut_radial(std::size_t n)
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
std::vector<double> make_single_values(std::size_t value_count, unsigned seed)
{
	auto result = make_values(value_count, seed);
	for (auto &value : result)
	{
		value = static_cast<double>(static_cast<float>(value));
	}
	return result;
}

class alignment_fixture
	: public cpu_execution_context_fixture
{
protected:
	template <typename T>
	array make_array(
		const extent_list_type &extents,
		const std::vector<double> &values
	) const
	{
		auto result = empty(
			make_descriptor(extents, numerical_type_of<T>::value),
			memory_resource_affinity::device,
			context
		);
		auto *data = static_cast<T*>(result.get_storage()->get_host_ptr());
		for (std::size_t i = 0; i < values.size(); ++i)
		{
			data[i] = static_cast<T>(values[i]);
		}
		return result;
	}

	template <typename T>
	array make_complex_array(
		const extent_list_type &extents,
		const complex_list_type &values
	) const
	{
		auto result = empty(
			make_descriptor(
				extents,
				numerical_type_of<std::complex<T>>::value
			),
			memory_resource_affinity::device,
			context
		);
		auto *data = static_cast<std::complex<T>*>(
			result.get_storage()->get_host_ptr()
		);
		for (std::size_t i = 0; i < values.size(); ++i)
		{
			data[i] = std::complex<T>(values[i]);
		}
		return result;
	}

	template <typename T>
	std::vector<double> read_real(const array &values) const
	{
		extent_list_type extents;
		values.get_descriptor().get_layout().get_extents(extents);
		const auto host = read_host<T>(values, count_of(extents));
		return std::vector<double>(host.begin(), host.end());
	}

	template <typename T>
	complex_list_type read_complex(const array &values) const
	{
		extent_list_type extents;
		values.get_descriptor().get_layout().get_extents(extents);
		const auto host =
			read_host<std::complex<T>>(values, count_of(extents));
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
		return em::match_ctf_slices(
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
		const auto n = data.get_extent();
		const auto h = n / 2 + 1;
		const auto &counts = data.get_counts();
		const auto spectra = read_spectra(data, window);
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
		const auto n = data.get_extent();
		const auto h = n / 2 + 1;
		const auto &counts = data.get_counts();
		const auto spectra = read_spectra(data, window);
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

} // anonymous namespace

TEST_CASE_METHOD(
	alignment_fixture,
	"match_ctf_slices should add to every score the sum over the "
	"frequencies of 2 Re(conj(P) X) - |P|^2, with P the slice of "
	"extract_slices times the image of ctf_2d",
	"[em_alignment][cpu]"
)
{
	const auto n = GENERATE(as<std::size_t>(), 7, 8);
	const auto padding = GENERATE(as<std::size_t>(), 1, 2);
	const auto window = GENERATE(
		em::gridding_window::nearest(),
		em::gridding_window::linear(),
		em::gridding_window::kaiser_bessel(1.5, 6.0)
	);
	search_case data(n, padding * n, {{ 2, 2, 2, 3 }}, 11);
	data.set_radial(make_cut_radial(n));

	const auto reference = compute_reference(data, window);

	CHECK( measure_gap(match_case<double>(data, window), reference) < 1e-11 );
	CHECK( measure_gap(match_case<float>(data, window), reference) < 1e-4 );
}

TEST_CASE_METHOD(
	alignment_fixture,
	"match_ctf_slices should sum into a score the batch axes the scores "
	"lack or hold with an extent of one",
	"[em_alignment][cpu]"
)
{
	const std::size_t n = 8;
	const count_list_type counts = {{ 2, 2, 3, 2 }};
	const auto window = em::gridding_window::linear();
	search_case data(n, 2 * n, counts, 17);
	data.set_radial(make_cut_radial(n));
	data.set_scores(std::vector<double>(data.get_score_count(), 0.0));
	const auto reference = compute_reference(data, window);
	const auto &terms = reference.first;
	const auto term_of = [&] (
		std::size_t i,
		std::size_t k,
		std::size_t r,
		std::size_t s
	)
	{
		return terms[((i * counts[1] + k) * counts[2] + r) * counts[3] + s];
	};
	const auto magnitude = std::accumulate(
		reference.second.begin(), reference.second.end(), 0.0
	);
	auto inputs = make_inputs<double>(data);

	SECTION( "the volumes" )
	{
		const auto priors = make_values(counts[0] * counts[2] * counts[3], 3);
		inputs[0] = make_array<double>(
			{ counts[0], 1, counts[2], counts[3] }, priors
		);

		const auto scores = read_real<double>(match(inputs, window));

		REQUIRE( scores.size() == priors.size() );
		for (std::size_t i = 0; i < counts[0]; ++i)
		for (std::size_t r = 0; r < counts[2]; ++r)
		for (std::size_t s = 0; s < counts[3]; ++s)
		{
			const auto element = (i * counts[2] + r) * counts[3] + s;
			const auto expected =
				priors[element] + term_of(i, 0, r, s) + term_of(i, 1, r, s);
			CHECK( std::abs(scores[element] - expected) < 1e-11 * magnitude );
		}
	}

	SECTION( "the images and the shifts" )
	{
		const auto priors = make_values(counts[1] * counts[2], 5);
		inputs[0] = make_array<double>({ counts[1], counts[2], 1 }, priors);

		const auto scores = read_real<double>(match(inputs, window));

		REQUIRE( scores.size() == priors.size() );
		for (std::size_t k = 0; k < counts[1]; ++k)
		for (std::size_t r = 0; r < counts[2]; ++r)
		{
			auto expected = priors[k * counts[2] + r];
			for (std::size_t i = 0; i < counts[0]; ++i)
			for (std::size_t s = 0; s < counts[3]; ++s)
			{
				expected += term_of(i, k, r, s);
			}
			CHECK(
				std::abs(scores[k * counts[2] + r] - expected) <
				1e-11 * magnitude
			);
		}
	}

	SECTION( "every axis, into scores without axes" )
	{
		inputs[0] = make_array<double>({}, { 0.25 });

		const auto scores = read_real<double>(match(inputs, window));

		REQUIRE( scores.size() == 1 );
		const auto expected =
			0.25 + std::accumulate(terms.begin(), terms.end(), 0.0);
		CHECK( std::abs(scores[0] - expected) < 1e-11 * magnitude );
	}
}

TEST_CASE_METHOD(
	alignment_fixture,
	"match_ctf_slices should leave a score of minus infinity as it is, read "
	"none of its operands, and give the other scores the bits they have "
	"without it",
	"[em_alignment][cpu]"
)
{
	const std::size_t n = 8;
	const count_list_type counts = {{ 2, 2, 2, 3 }};
	const auto window = em::gridding_window::linear();
	search_case data(n, n, counts, 23);
	const auto unmasked = match_case<float>(data, window);

	// Every score of the second volume, every shift of one image and
	// transform, and one score more.
	auto priors = data.get_scores();
	std::vector<bool> masked(priors.size(), false);
	for (std::size_t element = 0; element < priors.size(); ++element)
	{
		const auto s = element % counts[3];
		const auto r = element / counts[3] % counts[2];
		const auto k = element / (counts[3] * counts[2]) % counts[1];
		const auto i = element / (counts[3] * counts[2] * counts[1]);
		masked[element] =
			k == 1 ||
			(i == 1 && r == 0) ||
			(i == 0 && r == 1 && s == 2);
		if (masked[element])
		{
			priors[element] = minus_infinity;
		}
	}
	data.set_scores(priors);
	data.poison_volume(1);

	const auto scores = match_case<float>(data, window);

	REQUIRE( scores.size() == unmasked.size() );
	for (std::size_t element = 0; element < scores.size(); ++element)
	{
		INFO( "score " << element );
		if (masked[element])
		{
			CHECK( scores[element] == minus_infinity );
		}
		else
		{
			CHECK( scores[element] == unmasked[element] );
		}
	}
}

TEST_CASE_METHOD(
	alignment_fixture,
	"match_ctf_slices should evaluate a score that is not a number or is "
	"plus infinity",
	"[em_alignment][cpu]"
)
{
	const auto window = em::gridding_window::linear();
	search_case data(8, 8, {{ 1, 1, 1, 3 }}, 29);
	data.set_scores(
		{
			std::numeric_limits<double>::quiet_NaN(),
			std::numeric_limits<double>::infinity(),
			0.5
		}
	);

	const auto scores = match_case<double>(data, window);

	REQUIRE( scores.size() == 3 );
	CHECK( std::isnan(scores[0]) );
	CHECK( scores[1] == std::numeric_limits<double>::infinity() );
	CHECK( std::isfinite(scores[2]) );
	CHECK( scores[2] != 0.5 );
}

TEST_CASE_METHOD(
	alignment_fixture,
	"match_ctf_slices should give the scores to add to when every radial "
	"weight is 0",
	"[em_alignment][cpu]"
)
{
	const auto window = em::gridding_window::linear();
	search_case data(8, 8, {{ 2, 1, 2, 2 }}, 31);
	data.set_radial(std::vector<double>(5, 0.0));

	const auto scores = match_case<float>(data, window);

	const auto priors = read_real<float>(make_inputs<float>(data)[0]);
	CHECK( scores == priors );
}

TEST_CASE_METHOD(
	alignment_fixture,
	"match_ctf_slices should score a shift as the same translation of the "
	"transform",
	"[em_alignment][cpu]"
)
{
	const std::size_t n = 8;
	const count_list_type counts = {{ 2, 1, 2, 3 }};
	const auto window = em::gridding_window::linear();
	search_case data(n, 2 * n, counts, 37);
	data.set_radial(make_cut_radial(n));
	const auto reference = compute_reference(data, window);
	auto inputs = make_inputs<double>(data);
	inputs[3] = make_array<double>(
		{ counts[2], counts[3], 3, 4 }, data.make_moved_transforms()
	);
	inputs[4] = make_array<double>({ 2 }, { 0.0, 0.0 });

	const auto moved = read_real<double>(match(inputs, window));

	CHECK( measure_gap(moved, reference) < 1e-11 );
	CHECK( measure_gap(match_case<double>(data, window), reference) < 1e-11 );
}

TEST_CASE_METHOD(
	alignment_fixture,
	"match_ctf_slices should score an image made from a slice highest at "
	"the transform and the shift it was made with",
	"[em_alignment][cpu]"
)
{
	const std::size_t n = 8;
	const auto h = n / 2 + 1;
	const count_list_type counts = {{ 1, 1, 3, 3 }};
	const std::size_t own_transform = 1;
	const std::size_t own_shift = 2;
	const auto window = em::gridding_window::linear();
	search_case data(n, 2 * n, counts, 41);
	data.set_scores(std::vector<double>(data.get_score_count(), 0.0));
	auto inputs = make_inputs<double>(data);

	// The image is the slice of every transform and shift times the CTF,
	// of which the one at the chosen transform and shift is kept.
	const auto slices = read_complex<double>(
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
	const auto transfer = read_real<double>(
		em::ctf_2d(
			make_array<double>({ 4 }, data.get_ctf()),
			n,
			make_optics(),
			case_pixel_size,
			context
		)
	);
	complex_list_type image(n * h);
	const auto first = (own_transform * counts[3] + own_shift) * n * h;
	for (std::size_t position = 0; position < n * h; ++position)
	{
		image[position] = transfer[position] * slices[first + position];
	}
	inputs[1] = make_complex_array<double>({ n, h }, image);

	const auto scores = read_real<double>(match(inputs, window));

	const auto best = std::max_element(scores.begin(), scores.end());
	CHECK(
		static_cast<std::size_t>(best - scores.begin()) ==
		own_transform * counts[3] + own_shift
	);
	CHECK( *best > 0.0 );
}

TEST_CASE_METHOD(
	alignment_fixture,
	"insert_ctf_slices should insert an image at the transform and the "
	"shift match_ctf_slices scores highest as it inserts the image made "
	"without the shift",
	"[em_alignment][cpu]"
)
{
	const std::size_t n = 8;
	const auto h = n / 2 + 1;
	const std::size_t big = 2 * n;
	const count_list_type counts = {{ 1, 1, 3, 3 }};
	const std::size_t own_transform = 2;
	const std::size_t own_shift = 1;
	const auto window = em::gridding_window::linear();
	search_case data(n, big, counts, 43);
	data.set_scores(std::vector<double>(data.get_score_count(), 0.0));
	auto inputs = make_inputs<double>(data);
	const auto unit_radial =
		make_array<double>({ h }, std::vector<double>(h, 1.0));
	const auto first_element =
		data.get_transforms().begin() +
		static_cast<std::ptrdiff_t>(12 * own_transform);
	const std::vector<double> own_matrix(first_element, first_element + 12);
	const auto first_component =
		data.get_shifts().begin() + static_cast<std::ptrdiff_t>(2 * own_shift);
	const std::vector<double> own_translation(
		first_component, first_component + 2
	);

	// The moved image is the slice at the chosen transform and shift
	// times the CTF, and the plain image the slice at the transform alone.
	const auto transfer = read_real<double>(
		em::ctf_2d(
			make_array<double>({ 4 }, data.get_ctf()),
			n,
			make_optics(),
			case_pixel_size,
			context
		)
	);
	const auto moved_slices = read_complex<double>(
		em::extract_slices(
			inputs[2],
			make_array<double>(
				{ counts[2], counts[3], 3, 4 },
				data.make_moved_transforms()
			),
			unit_radial,
			n,
			window,
			context
		)
	);
	const auto plain_slice = read_complex<double>(
		em::extract_slices(
			inputs[2],
			make_array<double>({ 3, 4 }, own_matrix),
			unit_radial,
			n,
			window,
			context
		)
	);
	complex_list_type moved_image(n * h);
	complex_list_type plain_image(n * h);
	const auto first = (own_transform * counts[3] + own_shift) * n * h;
	for (std::size_t position = 0; position < n * h; ++position)
	{
		moved_image[position] =
			transfer[position] * moved_slices[first + position];
		plain_image[position] = transfer[position] * plain_slice[position];
	}

	inputs[1] = make_complex_array<double>({ n, h }, moved_image);
	const auto scores = read_real<double>(match(inputs, window));
	const auto best = static_cast<std::size_t>(
		std::max_element(scores.begin(), scores.end()) - scores.begin()
	);
	REQUIRE( best == own_transform * counts[3] + own_shift );

	const extent_list_type volume = { big, big, big / 2 + 1 };
	const auto insert = [&](
		const complex_list_type &image,
		const std::vector<double> &translation
	)
	{
		return em::insert_ctf_slices(
			zeros(
				make_descriptor(volume, numerical_type::complex_float64),
				memory_resource_affinity::device,
				context
			),
			zeros(
				make_descriptor(volume, numerical_type::float64),
				memory_resource_affinity::device,
				context
			),
			make_complex_array<double>({ n, h }, image),
			make_array<double>({ 3, 4 }, own_matrix),
			make_array<double>({ 2 }, translation),
			make_array<double>({ 4 }, data.get_ctf()),
			make_array<double>({}, { 1.0 }),
			unit_radial,
			window,
			make_optics(),
			case_pixel_size,
			context
		);
	};
	const auto moved = insert(moved_image, own_translation);
	const auto plain = insert(plain_image, { 0.0, 0.0 });

	const auto moved_numerator = read_complex<double>(moved.first);
	const auto plain_numerator = read_complex<double>(plain.first);
	double gap = 0.0;
	double largest = 0.0;
	for (std::size_t i = 0; i < moved_numerator.size(); ++i)
	{
		gap = std::max(gap, std::abs(moved_numerator[i] - plain_numerator[i]));
		largest = std::max(largest, std::abs(plain_numerator[i]));
	}
	CHECK( largest > 0.0 );
	CHECK( gap < 1e-10 * largest );
	CHECK(
		read_real<double>(moved.second) == read_real<double>(plain.second)
	);
}

TEST_CASE_METHOD(
	alignment_fixture,
	"match_ctf_slices should give every score of a batch the bits of its "
	"own call, into the output it is given and in place",
	"[em_alignment][cpu]"
)
{
	const std::size_t n = 8;
	const count_list_type counts = {{ 2, 2, 2, 2 }};
	const auto window = em::gridding_window::linear();
	search_case data(n, 12, counts, 43);
	data.set_radial(make_cut_radial(n));
	auto inputs = make_inputs<float>(data);

	auto out = empty(
		make_descriptor(
			{ counts[0], counts[1], counts[2], counts[3] },
			numerical_type::float32
		),
		memory_resource_affinity::device,
		context
	);
	const auto batch = match(inputs, window, &out);
	REQUIRE( batch.get_storage() == out.get_storage() );
	const auto scores = read_real<float>(batch);

	std::size_t element = 0;
	for (std::size_t i = 0; i < counts[0]; ++i)
	for (std::size_t k = 0; k < counts[1]; ++k)
	for (std::size_t r = 0; r < counts[2]; ++r)
	for (std::size_t s = 0; s < counts[3]; ++s)
	{
		const auto at = [] (std::size_t position)
		{
			return dynamic_subscript(static_cast<std::ptrdiff_t>(position));
		};
		const std::array<dynamic_subscript, 4> score_subscripts = {{
			at(i), at(k), at(r), at(s)
		}};
		const std::array<dynamic_subscript, 2> first_subscripts = {{
			at(i), dynamic_subscript(ellipsis())
		}};
		const std::array<dynamic_subscript, 2> volume_subscripts = {{
			at(k), dynamic_subscript(ellipsis())
		}};
		const std::array<dynamic_subscript, 2> transform_subscripts = {{
			at(r), dynamic_subscript(ellipsis())
		}};
		const std::array<dynamic_subscript, 2> shift_subscripts = {{
			at(s), dynamic_subscript(ellipsis())
		}};
		const std::array<dynamic_subscript, 1> every_subscript = {{
			dynamic_subscript(ellipsis())
		}};
		std::vector<array> single;
		single.push_back(subarray(inputs[0], make_span(score_subscripts)));
		single.push_back(subarray(inputs[1], make_span(first_subscripts)));
		single.push_back(subarray(inputs[2], make_span(volume_subscripts)));
		single.push_back(subarray(inputs[3], make_span(transform_subscripts)));
		single.push_back(subarray(inputs[4], make_span(shift_subscripts)));
		single.push_back(subarray(inputs[5], make_span(first_subscripts)));
		single.push_back(subarray(inputs[6], make_span(every_subscript)));

		const auto score = read_real<float>(match(single, window));

		INFO( "score " << element );
		REQUIRE( score.size() == 1 );
		CHECK( score[0] == scores[element] );
		++element;
	}

	const auto in_place = match(inputs, window, &inputs[0]);
	REQUIRE( in_place.get_storage() == inputs[0].get_storage() );
	CHECK( read_real<float>(in_place) == scores );
}

TEST_CASE_METHOD(
	alignment_fixture,
	"match_ctf_slices should keep the axes along which the scores to add to "
	"repeat one element",
	"[em_alignment][cpu]"
)
{
	const std::size_t n = 8;
	const count_list_type counts = {{ 2, 1, 2, 3 }};
	const extent_list_type extents = {
		counts[0], counts[1], counts[2], counts[3]
	};
	const auto window = em::gridding_window::linear();
	search_case data(n, n, counts, 47);
	const std::vector<double> shared = { 0.5, -1.25, 2.0 };
	std::vector<double> repeated;
	for (std::size_t element = 0; element < data.get_score_count(); ++element)
	{
		repeated.push_back(shared[element % counts[3]]);
	}
	data.set_scores(repeated);
	const auto expected = match_case<float>(data, window);
	auto inputs = make_inputs<float>(data);
	auto priors = make_array<float>({ counts[3] }, shared);
	inputs[0] = broadcast_to(priors, make_span(extents));

	const auto scores = read_real<float>(match(inputs, window));

	CHECK( scores == expected );
}

TEST_CASE_METHOD(
	alignment_fixture,
	"match_ctf_slices should read views of every other element of larger "
	"arrays",
	"[em_alignment][cpu]"
)
{
	const std::size_t n = 6;
	const auto h = n / 2 + 1;
	const count_list_type counts = {{ 2, 1, 2, 2 }};
	const auto window = em::gridding_window::linear();
	search_case data(n, n, counts, 53);
	data.set_radial(make_cut_radial(n));
	const auto expected = match_case<double>(data, window);
	auto inputs = make_inputs<double>(data);

	// Scores (2, 1, 2, 2) within (2, 1, 2, 4), images (2, 1, 1, 1, 6, 4)
	// within (2, 1, 1, 1, 12, 8), shifts (2, 2) within (4, 4), CTF
	// parameters (2, 1, 1, 1, 4) within (2, 1, 1, 1, 8) and radial weights
	// (4) within (8).
	const auto spectra = read_complex<double>(inputs[1]);
	std::vector<double> wide_scores(2 * 2 * 4, 100.0);
	complex_list_type wide_images(2 * 12 * 8, complex_type(100.0));
	std::vector<double> wide_shifts(4 * 4, 100.0);
	std::vector<double> wide_ctf(2 * 8, 100.0);
	std::vector<double> wide_radial(2 * h, 100.0);
	for (std::size_t element = 0; element < 8; ++element)
	{
		wide_scores[element / 2 * 4 + 2 * (element % 2)] =
			data.get_scores()[element];
		wide_ctf[element / 4 * 8 + 2 * (element % 4)] =
			data.get_ctf()[element];
	}
	for (std::size_t i = 0; i < 2; ++i)
	for (std::size_t row = 0; row < n; ++row)
	for (std::size_t column = 0; column < h; ++column)
	{
		wide_images[(i * 12 + 2 * row) * 8 + 2 * column] =
			spectra[(i * n + row) * h + column];
	}
	for (std::size_t s = 0; s < 2; ++s)
	for (std::size_t axis = 0; axis < 2; ++axis)
	{
		wide_shifts[2 * s * 4 + 2 * axis] = data.get_shifts()[2 * s + axis];
	}
	for (std::size_t shell = 0; shell < h; ++shell)
	{
		wide_radial[2 * shell] = data.get_radial()[shell];
	}

	auto scores = make_array<double>({ 2, 1, 2, 4 }, wide_scores);
	auto images =
		make_complex_array<double>({ 2, 1, 1, 1, 12, 8 }, wide_images);
	auto shifts = make_array<double>({ 4, 4 }, wide_shifts);
	auto ctf = make_array<double>({ 2, 1, 1, 1, 8 }, wide_ctf);
	auto radial = make_array<double>({ 2 * h }, wide_radial);
	const std::array<dynamic_subscript, 2> last_subscripts = {{
		dynamic_subscript(ellipsis()), slice(0, 2, 2)
	}};
	const std::array<dynamic_subscript, 3> image_subscripts = {{
		dynamic_subscript(ellipsis()), slice(0, n, 2), slice(0, h, 2)
	}};
	const std::array<dynamic_subscript, 2> shift_subscripts = {{
		slice(0, 2, 2), slice(0, 2, 2)
	}};
	const std::array<dynamic_subscript, 2> ctf_subscripts = {{
		dynamic_subscript(ellipsis()), slice(0, 4, 2)
	}};
	const std::array<dynamic_subscript, 1> radial_subscripts = {{
		slice(0, h, 2)
	}};
	inputs[0] = subarray(scores, make_span(last_subscripts));
	inputs[1] = subarray(images, make_span(image_subscripts));
	inputs[4] = subarray(shifts, make_span(shift_subscripts));
	inputs[5] = subarray(ctf, make_span(ctf_subscripts));
	inputs[6] = subarray(radial, make_span(radial_subscripts));

	const auto result = read_real<double>(match(inputs, window));

	CHECK( result == expected );
}

TEST_CASE_METHOD(
	alignment_fixture,
	"match_ctf_slices should reject operands of the wrong shape or "
	"precision, and a pixel size that is not positive",
	"[em_alignment][cpu]"
)
{
	const auto window = em::gridding_window::linear();
	const search_case data(8, 8, {{ 2, 1, 2, 2 }}, 59);
	auto inputs = make_inputs<float>(data);
	CHECK_NOTHROW( match(inputs, window) );

	SECTION( "scores that do not broadcast" )
	{
		inputs[0] = make_array<float>({ 3, 1, 2, 2 }, {});
		CHECK_THROWS_AS( match(inputs, window), std::invalid_argument );
	}

	SECTION( "images that are not half spectra" )
	{
		inputs[1] = make_complex_array<float>({ 2, 1, 1, 1, 8, 8 }, {});
		CHECK_THROWS_AS( match(inputs, window), std::invalid_argument );
	}

	SECTION( "volumes that are not cubic" )
	{
		inputs[2] = make_complex_array<float>({ 8, 6, 5 }, {});
		CHECK_THROWS_AS( match(inputs, window), std::invalid_argument );
	}

	SECTION( "transforms that are not 3x4" )
	{
		inputs[3] = make_array<float>({ 2, 1, 4, 4 }, {});
		CHECK_THROWS_AS( match(inputs, window), std::invalid_argument );
	}

	SECTION( "shifts without two components" )
	{
		inputs[4] = make_array<float>({ 2, 3 }, {});
		CHECK_THROWS_AS( match(inputs, window), std::invalid_argument );
	}

	SECTION( "CTF parameters without four components" )
	{
		inputs[5] = make_array<float>({ 2, 1, 1, 1, 3 }, {});
		CHECK_THROWS_AS( match(inputs, window), std::invalid_argument );
	}

	SECTION( "radial weights without a weight per shell" )
	{
		inputs[6] = make_array<float>({ 4 }, {});
		CHECK_THROWS_AS( match(inputs, window), std::invalid_argument );
	}

	SECTION( "operands of another precision" )
	{
		inputs[4] = make_array<double>({ 2, 2 }, {});
		CHECK_THROWS_AS( match(inputs, window), std::invalid_argument );
	}

	SECTION( "a pixel size of 0" )
	{
		CHECK_THROWS_AS(
			em::match_ctf_slices(
				inputs[0],
				inputs[1],
				inputs[2],
				inputs[3],
				inputs[4],
				inputs[5],
				inputs[6],
				window,
				make_optics(),
				0.0,
				context
			),
			std::invalid_argument
		);
	}
}

TEST_CASE_METHOD(
	alignment_fixture,
	"correlate_ctf_slices should add to the sums of every shell the weight "
	"of the hypothesis times the sums over the frequencies of the shell of "
	"Re(conj(P) X) and of |P|^2, with P the slice of extract_slices times "
	"the image of ctf_2d",
	"[em_alignment][cpu]"
)
{
	const auto n = GENERATE(as<std::size_t>(), 7, 8);
	const auto padding = GENERATE(as<std::size_t>(), 1, 2);
	const auto window = GENERATE(
		em::gridding_window::nearest(),
		em::gridding_window::linear(),
		em::gridding_window::kaiser_bessel(1.5, 6.0)
	);
	const count_list_type counts = {{ 2, 2, 2, 3 }};
	const extent_list_type batch = {
		counts[0], counts[1], counts[2], counts[3]
	};
	search_case data(n, padding * n, counts, 61);
	data.set_radial(make_cut_radial(n));
	const auto start = make_start(data, data.get_score_count(), 7);

	const auto expected = sum_terms(
		data,
		compute_shell_terms(data, window),
		{{ true, true, true, true }},
		start
	);

	CHECK(
		measure_shell_gap(
			correlate_case<double>(data, batch, start, window), expected
		) < 1e-11
	);
	CHECK(
		measure_shell_gap(
			correlate_case<float>(data, batch, start, window), expected
		) < 1e-4
	);
}

TEST_CASE_METHOD(
	alignment_fixture,
	"correlate_ctf_slices should give, under a weight of 1, sums whose "
	"2 cross - power added over the shells is what match_ctf_slices adds "
	"to a score",
	"[em_alignment][cpu]"
)
{
	const std::size_t n = 8;
	const auto h = n / 2 + 1;
	const count_list_type counts = {{ 2, 2, 2, 3 }};
	const extent_list_type batch = {
		counts[0], counts[1], counts[2], counts[3]
	};
	const auto window = em::gridding_window::linear();
	search_case data(n, 2 * n, counts, 67);
	data.set_radial(make_cut_radial(n));
	const auto reference = compute_reference(data, window);
	const auto scores = match_case<double>(data, window);
	const auto &priors = data.get_scores();

	auto unit = data;
	unit.set_scores(std::vector<double>(data.get_score_count(), 1.0));
	const std::vector<double> zero(data.get_score_count() * h, 0.0);
	const auto sums =
		correlate_case<double>(unit, batch, { zero, zero }, window);

	REQUIRE( sums.first.size() == scores.size() * h );
	for (std::size_t element = 0; element < scores.size(); ++element)
	{
		double added = 0.0;
		for (std::size_t shell = 0; shell < h; ++shell)
		{
			added +=
				2.0 * sums.first[element * h + shell] -
				sums.second[element * h + shell];
		}
		INFO( "score " << element );
		CHECK(
			std::abs(priors[element] + added - scores[element]) <
			1e-11 * (1.0 + reference.second[element])
		);
	}
}

TEST_CASE_METHOD(
	alignment_fixture,
	"correlate_ctf_slices should sum into its accumulators the batch axes "
	"they lack or hold with an extent of one",
	"[em_alignment][cpu]"
)
{
	const std::size_t n = 8;
	const count_list_type counts = {{ 2, 2, 3, 2 }};
	const auto window = em::gridding_window::linear();
	search_case data(n, 2 * n, counts, 17);
	data.set_radial(make_cut_radial(n));
	const auto terms = compute_shell_terms(data, window);

	SECTION( "the volumes" )
	{
		const extent_list_type batch = { counts[0], 1, counts[2], counts[3] };
		const auto start = make_start(data, count_of(batch), 3);

		const auto sums = correlate_case<double>(data, batch, start, window);

		const auto expected =
			sum_terms(data, terms, {{ true, false, true, true }}, start);
		CHECK( measure_shell_gap(sums, expected) < 1e-11 );
	}

	SECTION( "the images and the shifts" )
	{
		const extent_list_type batch = { counts[1], counts[2], 1 };
		const auto start = make_start(data, count_of(batch), 5);

		const auto sums = correlate_case<double>(data, batch, start, window);

		const auto expected =
			sum_terms(data, terms, {{ false, true, true, false }}, start);
		CHECK( measure_shell_gap(sums, expected) < 1e-11 );
	}

	SECTION( "every axis, into accumulators without batch axes" )
	{
		const auto start = make_start(data, 1, 9);

		const auto sums = correlate_case<double>(data, {}, start, window);

		const auto expected =
			sum_terms(data, terms, {{ false, false, false, false }}, start);
		CHECK( measure_shell_gap(sums, expected) < 1e-11 );
		CHECK(
			measure_shell_gap(
				correlate_case<float>(data, {}, start, window), expected
			) < 1e-4
		);
	}
}

TEST_CASE_METHOD(
	alignment_fixture,
	"correlate_ctf_slices should add nothing for a hypothesis whose weight "
	"is 0 and read none of its operands",
	"[em_alignment][cpu]"
)
{
	const std::size_t n = 8;
	const auto h = n / 2 + 1;
	const count_list_type counts = {{ 2, 2, 2, 3 }};
	const auto window = em::gridding_window::linear();
	search_case data(n, n, counts, 71);
	const search_case unmasked = data;
	const auto terms = compute_shell_terms(data, window);

	// Every hypothesis of the second volume, every shift of one image and
	// transform, and one hypothesis more. Half of the weights are -0.
	auto weights = data.get_scores();
	std::vector<bool> masked(weights.size(), false);
	for (std::size_t element = 0; element < weights.size(); ++element)
	{
		const auto s = element % counts[3];
		const auto r = element / counts[3] % counts[2];
		const auto k = element / (counts[3] * counts[2]) % counts[1];
		const auto i = element / (counts[3] * counts[2] * counts[1]);
		masked[element] =
			k == 1 ||
			(i == 1 && r == 0) ||
			(i == 0 && r == 1 && s == 2);
		if (masked[element])
		{
			weights[element] = element % 2 == 0 ? 0.0 : -0.0;
		}
	}
	data.set_scores(weights);
	data.poison_volume(1);

	SECTION( "with the bits the other hypotheses have without it" )
	{
		const extent_list_type batch = {
			counts[0], counts[1], counts[2], counts[3]
		};
		const auto start = make_start(data, data.get_score_count(), 3);
		const auto plain =
			correlate_case<float>(unmasked, batch, start, window);

		const auto sums = correlate_case<float>(data, batch, start, window);

		REQUIRE( sums.first.size() == plain.first.size() );
		for (std::size_t place = 0; place < sums.first.size(); ++place)
		{
			INFO( "element " << place / h << ", shell " << place % h );
			if (masked[place / h])
			{
				CHECK( sums.first[place] == start.first[place] );
				CHECK( sums.second[place] == start.second[place] );
			}
			else
			{
				CHECK( sums.first[place] == plain.first[place] );
				CHECK( sums.second[place] == plain.second[place] );
			}
		}
	}

	SECTION( "among the hypotheses summed into an accumulator" )
	{
		const extent_list_type batch = { counts[0], 1, counts[2], 1 };
		const auto start = make_start(data, count_of(batch), 5);

		const auto sums = correlate_case<double>(data, batch, start, window);

		const auto expected =
			sum_terms(data, terms, {{ true, false, true, false }}, start);
		CHECK( measure_shell_gap(sums, expected) < 1e-11 );
	}

	SECTION( "leaving its accumulators as they are when every weight is 0" )
	{
		data.set_scores(std::vector<double>(data.get_score_count(), 0.0));
		data.poison_volume(0);
		const auto start = make_start(data, 1, 7);

		const auto sums = correlate_case<float>(data, {}, start, window);

		CHECK( sums.first == start.first );
		CHECK( sums.second == start.second );
	}
}

TEST_CASE_METHOD(
	alignment_fixture,
	"correlate_ctf_slices should multiply by a weight that is negative or "
	"is not a number",
	"[em_alignment][cpu]"
)
{
	const std::size_t n = 8;
	const auto h = n / 2 + 1;
	const count_list_type counts = {{ 1, 1, 1, 3 }};
	const extent_list_type batch = { 3 };
	const auto window = em::gridding_window::linear();
	search_case data(n, n, counts, 73);
	const std::vector<double> zero(3 * h, 0.0);
	data.set_scores({ 1.0, 1.0, 1.0 });
	const auto unit =
		correlate_case<double>(data, batch, { zero, zero }, window);

	data.set_scores(
		{ std::numeric_limits<double>::quiet_NaN(), -2.0, 1.0 }
	);
	const auto sums =
		correlate_case<double>(data, batch, { zero, zero }, window);

	REQUIRE( sums.first.size() == 3 * h );
	for (std::size_t shell = 0; shell < h; ++shell)
	{
		INFO( "shell " << shell );
		CHECK( std::isnan(sums.first[shell]) );
		CHECK( std::isnan(sums.second[shell]) );
		CHECK( sums.first[h + shell] == -2.0 * unit.first[h + shell] );
		CHECK( sums.second[h + shell] == -2.0 * unit.second[h + shell] );
		CHECK( sums.first[2 * h + shell] == unit.first[2 * h + shell] );
		CHECK( sums.second[2 * h + shell] == unit.second[2 * h + shell] );
	}
	CHECK( unit.second[h + 1] > 0.0 );
}

TEST_CASE_METHOD(
	alignment_fixture,
	"correlate_ctf_slices should give its accumulators when every radial "
	"weight is 0",
	"[em_alignment][cpu]"
)
{
	const auto window = em::gridding_window::linear();
	const count_list_type counts = {{ 2, 1, 2, 2 }};
	search_case data(8, 8, counts, 31);
	data.set_radial(std::vector<double>(5, 0.0));
	const auto start = make_start(data, 4, 11);

	const auto sums =
		correlate_case<float>(data, { 2, 1, 2, 1 }, start, window);

	CHECK( sums.first == start.first );
	CHECK( sums.second == start.second );
}

TEST_CASE_METHOD(
	alignment_fixture,
	"correlate_ctf_slices should give the same sums into the outputs it is "
	"given and in place",
	"[em_alignment][cpu]"
)
{
	const std::size_t n = 8;
	const auto h = n / 2 + 1;
	const count_list_type counts = {{ 2, 2, 2, 2 }};
	const extent_list_type batch = { counts[0], 1, counts[2], 1 };
	const auto window = em::gridding_window::linear();
	search_case data(n, 12, counts, 79);
	data.set_radial(make_cut_radial(n));
	const auto start = make_start(data, count_of(batch), 13);
	auto inputs = make_correlation_inputs<float>(data, batch, start);
	const auto expected = read_sums<float>(correlate(inputs, window));

	auto cross_out = empty(
		make_descriptor(
			{ counts[0], 1, counts[2], 1, h }, numerical_type::float32
		),
		memory_resource_affinity::device,
		context
	);
	auto power_out = empty(
		make_descriptor(
			{ counts[0], 1, counts[2], 1, h }, numerical_type::float32
		),
		memory_resource_affinity::device,
		context
	);
	const auto given = correlate(inputs, window, &cross_out, &power_out);

	REQUIRE( given.first.get_storage() == cross_out.get_storage() );
	REQUIRE( given.second.get_storage() == power_out.get_storage() );
	CHECK( read_sums<float>(given) == expected );
	CHECK( read_real<float>(inputs[0]) == start.first );

	const auto in_place = correlate(inputs, window, &inputs[0], &inputs[1]);

	REQUIRE( in_place.first.get_storage() == inputs[0].get_storage() );
	REQUIRE( in_place.second.get_storage() == inputs[1].get_storage() );
	CHECK( read_sums<float>(in_place) == expected );
}

TEST_CASE_METHOD(
	alignment_fixture,
	"correlate_ctf_slices should give the sums of every element of a batch "
	"the bits of their own call",
	"[em_alignment][cpu]"
)
{
	const std::size_t n = 8;
	const auto h = n / 2 + 1;
	const count_list_type counts = {{ 2, 2, 2, 2 }};
	const extent_list_type batch = {
		counts[0], counts[1], counts[2], counts[3]
	};
	const auto window = em::gridding_window::linear();
	search_case data(n, 12, counts, 83);
	data.set_radial(make_cut_radial(n));
	const auto start = make_start(data, data.get_score_count(), 15);
	auto inputs = make_correlation_inputs<float>(data, batch, start);
	const auto sums = read_sums<float>(correlate(inputs, window));

	std::size_t element = 0;
	for (std::size_t i = 0; i < counts[0]; ++i)
	for (std::size_t k = 0; k < counts[1]; ++k)
	for (std::size_t r = 0; r < counts[2]; ++r)
	for (std::size_t s = 0; s < counts[3]; ++s)
	{
		const auto at = [] (std::size_t position)
		{
			return dynamic_subscript(static_cast<std::ptrdiff_t>(position));
		};
		const std::array<dynamic_subscript, 5> sum_subscripts = {{
			at(i), at(k), at(r), at(s), dynamic_subscript(ellipsis())
		}};
		const std::array<dynamic_subscript, 4> weight_subscripts = {{
			at(i), at(k), at(r), at(s)
		}};
		const std::array<dynamic_subscript, 2> first_subscripts = {{
			at(i), dynamic_subscript(ellipsis())
		}};
		const std::array<dynamic_subscript, 2> volume_subscripts = {{
			at(k), dynamic_subscript(ellipsis())
		}};
		const std::array<dynamic_subscript, 2> transform_subscripts = {{
			at(r), dynamic_subscript(ellipsis())
		}};
		const std::array<dynamic_subscript, 2> shift_subscripts = {{
			at(s), dynamic_subscript(ellipsis())
		}};
		const std::array<dynamic_subscript, 1> every_subscript = {{
			dynamic_subscript(ellipsis())
		}};
		std::vector<array> single;
		single.push_back(subarray(inputs[0], make_span(sum_subscripts)));
		single.push_back(subarray(inputs[1], make_span(sum_subscripts)));
		single.push_back(subarray(inputs[2], make_span(first_subscripts)));
		single.push_back(subarray(inputs[3], make_span(volume_subscripts)));
		single.push_back(subarray(inputs[4], make_span(transform_subscripts)));
		single.push_back(subarray(inputs[5], make_span(shift_subscripts)));
		single.push_back(subarray(inputs[6], make_span(first_subscripts)));
		single.push_back(subarray(inputs[7], make_span(weight_subscripts)));
		single.push_back(subarray(inputs[8], make_span(every_subscript)));

		const auto own = read_sums<float>(correlate(single, window));

		INFO( "element " << element );
		REQUIRE( own.first.size() == h );
		for (std::size_t shell = 0; shell < h; ++shell)
		{
			CHECK( own.first[shell] == sums.first[element * h + shell] );
			CHECK( own.second[shell] == sums.second[element * h + shell] );
		}
		++element;
	}
}

TEST_CASE_METHOD(
	alignment_fixture,
	"correlate_ctf_slices should keep the axes along which its "
	"accumulators repeat one element",
	"[em_alignment][cpu]"
)
{
	const std::size_t n = 8;
	const auto h = n / 2 + 1;
	const count_list_type counts = {{ 2, 1, 2, 3 }};
	const extent_list_type batch = {
		counts[0], counts[1], counts[2], counts[3]
	};
	const extent_list_type extents = {
		counts[0], counts[1], counts[2], counts[3], h
	};
	const auto window = em::gridding_window::linear();
	search_case data(n, n, counts, 47);
	const std::vector<double> shared = { 0.5, -1.25, 2.0, 0.0, 3.5 };
	std::vector<double> repeated;
	for (std::size_t place = 0; place < data.get_score_count() * h; ++place)
	{
		repeated.push_back(shared[place % h]);
	}
	const auto expected =
		correlate_case<float>(data, batch, { repeated, repeated }, window);

	auto inputs =
		make_correlation_inputs<float>(data, batch, { repeated, repeated });
	auto cross = make_array<float>({ h }, shared);
	auto power = make_array<float>({ h }, shared);
	inputs[0] = broadcast_to(cross, make_span(extents));
	inputs[1] = broadcast_to(power, make_span(extents));
	const auto sums = read_sums<float>(correlate(inputs, window));

	CHECK( sums == expected );
}

TEST_CASE_METHOD(
	alignment_fixture,
	"correlate_ctf_slices should read views of every other element of "
	"larger arrays",
	"[em_alignment][cpu]"
)
{
	const std::size_t n = 6;
	const auto h = n / 2 + 1;
	const count_list_type counts = {{ 2, 1, 2, 2 }};
	const extent_list_type batch = { 2, 1, 2, 1 };
	const auto window = em::gridding_window::linear();
	search_case data(n, n, counts, 53);
	data.set_radial(make_cut_radial(n));
	const auto start = make_start(data, 4, 17);
	const auto expected = correlate_case<double>(data, batch, start, window);
	auto inputs = make_correlation_inputs<double>(data, batch, start);

	// Accumulators (2, 1, 2, 1, 4) within (2, 1, 2, 1, 8), images
	// (2, 1, 1, 1, 6, 4) within (2, 1, 1, 1, 12, 8), shifts (2, 2) within
	// (4, 4), CTF parameters (2, 1, 1, 1, 4) within (2, 1, 1, 1, 8),
	// weights (2, 1, 2, 2) within (2, 1, 2, 4) and radial weights (4)
	// within (8).
	const auto spectra = read_complex<double>(inputs[2]);
	std::vector<double> wide_cross(4 * 2 * h, 100.0);
	std::vector<double> wide_power(4 * 2 * h, 100.0);
	complex_list_type wide_images(2 * 12 * 8, complex_type(100.0));
	std::vector<double> wide_shifts(4 * 4, 100.0);
	std::vector<double> wide_ctf(2 * 8, 100.0);
	std::vector<double> wide_weights(2 * 2 * 4, 100.0);
	std::vector<double> wide_radial(2 * h, 100.0);
	for (std::size_t place = 0; place < 4 * h; ++place)
	{
		wide_cross[2 * place] = start.first[place];
		wide_power[2 * place] = start.second[place];
	}
	for (std::size_t element = 0; element < 8; ++element)
	{
		wide_weights[element / 2 * 4 + 2 * (element % 2)] =
			data.get_scores()[element];
		wide_ctf[element / 4 * 8 + 2 * (element % 4)] =
			data.get_ctf()[element];
	}
	for (std::size_t i = 0; i < 2; ++i)
	for (std::size_t row = 0; row < n; ++row)
	for (std::size_t column = 0; column < h; ++column)
	{
		wide_images[(i * 12 + 2 * row) * 8 + 2 * column] =
			spectra[(i * n + row) * h + column];
	}
	for (std::size_t s = 0; s < 2; ++s)
	for (std::size_t axis = 0; axis < 2; ++axis)
	{
		wide_shifts[2 * s * 4 + 2 * axis] = data.get_shifts()[2 * s + axis];
	}
	for (std::size_t shell = 0; shell < h; ++shell)
	{
		wide_radial[2 * shell] = data.get_radial()[shell];
	}
	auto cross = make_array<double>({ 2, 1, 2, 1, 2 * h }, wide_cross);
	auto power = make_array<double>({ 2, 1, 2, 1, 2 * h }, wide_power);
	auto images =
		make_complex_array<double>({ 2, 1, 1, 1, 12, 8 }, wide_images);
	auto shifts = make_array<double>({ 4, 4 }, wide_shifts);
	auto ctf = make_array<double>({ 2, 1, 1, 1, 8 }, wide_ctf);
	auto weights = make_array<double>({ 2, 1, 2, 4 }, wide_weights);
	auto radial = make_array<double>({ 2 * h }, wide_radial);

	const std::array<dynamic_subscript, 2> shell_subscripts = {{
		dynamic_subscript(ellipsis()), slice(0, h, 2)
	}};
	const std::array<dynamic_subscript, 3> image_subscripts = {{
		dynamic_subscript(ellipsis()), slice(0, n, 2), slice(0, h, 2)
	}};
	const std::array<dynamic_subscript, 2> shift_subscripts = {{
		slice(0, 2, 2), slice(0, 2, 2)
	}};
	const std::array<dynamic_subscript, 2> ctf_subscripts = {{
		dynamic_subscript(ellipsis()), slice(0, 4, 2)
	}};
	const std::array<dynamic_subscript, 2> weight_subscripts = {{
		dynamic_subscript(ellipsis()), slice(0, 2, 2)
	}};
	inputs[0] = subarray(cross, make_span(shell_subscripts));
	inputs[1] = subarray(power, make_span(shell_subscripts));
	inputs[2] = subarray(images, make_span(image_subscripts));
	inputs[5] = subarray(shifts, make_span(shift_subscripts));
	inputs[6] = subarray(ctf, make_span(ctf_subscripts));
	inputs[7] = subarray(weights, make_span(weight_subscripts));
	inputs[8] = subarray(radial, make_span(shell_subscripts));

	const auto sums = read_sums<double>(correlate(inputs, window));

	CHECK( sums == expected );
}

TEST_CASE_METHOD(
	alignment_fixture,
	"correlate_ctf_slices should reject operands of the wrong shape or "
	"precision, and a pixel size that is not positive",
	"[em_alignment][cpu]"
)
{
	const auto window = em::gridding_window::linear();
	const search_case data(8, 8, {{ 2, 1, 2, 2 }}, 59);
	const auto start = make_start(data, 4, 19);
	auto inputs =
		make_correlation_inputs<float>(data, { 2, 1, 2, 1 }, start);
	CHECK_NOTHROW( correlate(inputs, window) );

	SECTION( "accumulators that do not broadcast" )
	{
		inputs[0] = make_array<float>({ 3, 1, 2, 1, 5 }, {});
		inputs[1] = make_array<float>({ 3, 1, 2, 1, 5 }, {});
		CHECK_THROWS_AS( correlate(inputs, window), std::invalid_argument );
	}

	SECTION( "accumulators without a sum per shell" )
	{
		inputs[0] = make_array<float>({ 2, 1, 2, 1, 4 }, {});
		inputs[1] = make_array<float>({ 2, 1, 2, 1, 4 }, {});
		CHECK_THROWS_AS( correlate(inputs, window), std::invalid_argument );
	}

	SECTION( "images that are not half spectra" )
	{
		inputs[2] = make_complex_array<float>({ 2, 1, 1, 1, 8, 8 }, {});
		CHECK_THROWS_AS( correlate(inputs, window), std::invalid_argument );
	}

	SECTION( "volumes that are not cubic" )
	{
		inputs[3] = make_complex_array<float>({ 8, 6, 5 }, {});
		CHECK_THROWS_AS( correlate(inputs, window), std::invalid_argument );
	}

	SECTION( "transforms that are not 3x4" )
	{
		inputs[4] = make_array<float>({ 2, 1, 4, 4 }, {});
		CHECK_THROWS_AS( correlate(inputs, window), std::invalid_argument );
	}

	SECTION( "shifts without two components" )
	{
		inputs[5] = make_array<float>({ 2, 3 }, {});
		CHECK_THROWS_AS( correlate(inputs, window), std::invalid_argument );
	}

	SECTION( "CTF parameters without four components" )
	{
		inputs[6] = make_array<float>({ 2, 1, 1, 1, 3 }, {});
		CHECK_THROWS_AS( correlate(inputs, window), std::invalid_argument );
	}

	SECTION( "weights that do not broadcast" )
	{
		inputs[7] = make_array<float>({ 2, 1, 2, 3 }, {});
		CHECK_THROWS_AS( correlate(inputs, window), std::invalid_argument );
	}

	SECTION( "radial weights without a weight per shell" )
	{
		inputs[8] = make_array<float>({ 4 }, {});
		CHECK_THROWS_AS( correlate(inputs, window), std::invalid_argument );
	}

	SECTION( "operands of another precision" )
	{
		inputs[7] = make_array<double>({ 2, 1, 2, 2 }, {});
		CHECK_THROWS_AS( correlate(inputs, window), std::invalid_argument );
	}

	SECTION( "a pixel size of 0" )
	{
		CHECK_THROWS_AS(
			em::correlate_ctf_slices(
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
				0.0,
				context
			),
			std::invalid_argument
		);
	}
}
