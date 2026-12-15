// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/em/skeletons/central_slice/prepared_slice_volumes.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_disc.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_extractor.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_matching_layout_plan.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/em/skeletons/central_slice/slice_score_statistic.hpp>
#include <backends/cpu/loops/layouts/operand_core.hpp>
#include <backends/cpu/loops/loop_schedule.hpp>

#include <rexlib/backends/cpu/hardware/cpu_program.hpp>
#include <rexlib/backends/cpu/hardware/thread_pool.hpp>
#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/em/ops/parameters/gridding_window.hpp>

#include "slice_insertion_cases.hpp"
#include "slice_matching_cases.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <limits>
#include <memory>
#include <random>
#include <utility>
#include <vector>

namespace rexlib
{
namespace test
{

/**
 * @brief The number of inputs of a matching.
 */
REXLIB_CONST_CONSTEXPR std::size_t matching_input_count = 7;

/**
 * @brief The batch extents of each input of a matching, in the order of
 * the inputs: scores, images, volumes, transforms, shifts, CTF parameters
 * and radial weights.
 */
using matching_batches =
	std::array<std::vector<std::size_t>, matching_input_count>;

/**
 * @brief The operands of one matching, with contiguous layouts.
 *
 * The values are random. The scores are finite, the transforms are skewed
 * and translated, and the radial weights are positive.
 *
 * @tparam T The real type of the operands.
 */
template <typename T>
class matching_case
{
public:
	matching_case(
		std::size_t slice_extent,
		std::size_t volume_extent,
		matching_batches batches,
		unsigned seed
	)
		: m_slice_extent(slice_extent)
		, m_volume_extent(volume_extent)
		, m_batches(std::move(batches))
		, m_scores(count_elements(m_batches[0]))
		, m_images(count_elements(get_extents(1)))
		, m_volumes(count_elements(get_extents(2)))
		, m_transforms(count_elements(get_extents(3)))
		, m_shifts(count_elements(get_extents(4)))
		, m_parameters(count_elements(get_extents(5)))
		, m_radial(count_elements(get_extents(6)))
	{
		std::mt19937 engine(seed);
		std::uniform_real_distribution<double> unit(-1.0, 1.0);
		const auto draw_complex = [&]
		{
			const auto real = unit(engine);
			return std::complex<T>(T(real), T(unit(engine)));
		};

		for (auto &value : m_scores)
		{
			value = T(unit(engine));
		}
		std::generate(m_images.begin(), m_images.end(), draw_complex);
		std::generate(m_volumes.begin(), m_volumes.end(), draw_complex);
		for (std::size_t i = 0; i < m_transforms.size(); ++i)
		{
			const auto row = (i % 12) / 4;
			const auto column = i % 4;
			const auto identity = row == column ? 1.0 : 0.0;
			m_transforms[i] = column == 3
				? T(unit(engine))
				: T(identity + 0.3 * unit(engine));
		}
		for (auto &value : m_shifts)
		{
			value = T(1.5 * unit(engine));
		}

		std::uniform_real_distribution<double> defocus(8000, 25000);
		std::uniform_real_distribution<double> angle(0, pi);
		std::uniform_real_distribution<double> phase_shift(0, 0.5);
		for (std::size_t i = 0; i < m_parameters.size(); i += 4)
		{
			m_parameters[i] = T(defocus(engine));
			m_parameters[i + 1] = T(defocus(engine));
			m_parameters[i + 2] = T(angle(engine));
			m_parameters[i + 3] = T(phase_shift(engine));
		}

		std::uniform_real_distribution<double> weight(0.5, 1.5);
		for (auto &value : m_radial)
		{
			value = T(weight(engine));
		}
	}

	std::size_t get_slice_extent() const { return m_slice_extent; }
	std::size_t get_volume_extent() const { return m_volume_extent; }

	/**
	 * @brief Get the batch extents of an input.
	 */
	const std::vector<std::size_t>& get_batch(std::size_t input) const
	{
		return m_batches[input];
	}

	/**
	 * @brief Get the extents of an input: those of its batch, then those
	 * of its core.
	 */
	std::vector<std::size_t> get_extents(std::size_t input) const
	{
		const auto n = m_slice_extent;
		const auto big = m_volume_extent;
		const std::array<std::vector<std::size_t>, matching_input_count>
			cores = {{
				{},
				{ n, n / 2 + 1 },
				{ big, big, big / 2 + 1 },
				{ 3, 4 },
				{ 2 },
				{ 4 },
				{ n / 2 + 1 }
			}};

		auto result = m_batches[input];
		result.insert(
			result.end(), cores[input].begin(), cores[input].end()
		);
		return result;
	}

	const std::vector<T>& get_scores() const { return m_scores; }
	const complex_vector<T>& get_images() const { return m_images; }
	const complex_vector<T>& get_volumes() const { return m_volumes; }
	const std::vector<T>& get_transforms() const { return m_transforms; }
	const std::vector<T>& get_shifts() const { return m_shifts; }
	const std::vector<T>& get_parameters() const { return m_parameters; }
	const std::vector<T>& get_radial() const { return m_radial; }
	std::vector<T>& get_scores() { return m_scores; }
	complex_vector<T>& get_images() { return m_images; }
	complex_vector<T>& get_volumes() { return m_volumes; }
	std::vector<T>& get_radial() { return m_radial; }

private:
	std::size_t m_slice_extent;
	std::size_t m_volume_extent;
	matching_batches m_batches;
	std::vector<T> m_scores;
	complex_vector<T> m_images;
	complex_vector<T> m_volumes;
	std::vector<T> m_transforms;
	std::vector<T> m_shifts;
	std::vector<T> m_parameters;
	std::vector<T> m_radial;
};

/**
 * @brief A search: two images against two volumes under three transforms
 * and three shifts, the volumes summed.
 *
 * The batch axes are (image, volume, transform, shift). Every image has
 * CTF parameters of its own, and the radial weights are shared.
 */
template <typename T>
matching_case<T> make_search_case(
	std::size_t slice_extent,
	std::size_t volume_extent,
	unsigned seed
)
{
	return matching_case<T>(
		slice_extent,
		volume_extent,
		{{
			{ 2, 1, 3, 3 },
			{ 2, 1, 1, 1 },
			{ 2, 1, 1 },
			{ 3, 1 },
			{ 3 },
			{ 2, 1, 1, 1 },
			{}
		}},
		seed
	);
}

/**
 * @brief Two images against one volume under three transforms, each image
 * with two shifts, CTF parameters and radial weights of its own.
 *
 * The batch axes are (image, transform, shift). The radial weights of the
 * second image end one shell early.
 */
template <typename T>
matching_case<T> make_local_case(
	std::size_t slice_extent,
	std::size_t volume_extent,
	unsigned seed
)
{
	matching_case<T> result(
		slice_extent,
		volume_extent,
		{{
			{ 2, 3, 2 },
			{ 2, 1, 1 },
			{},
			{ 3, 1 },
			{ 2, 1, 2 },
			{ 2, 1, 1 },
			{ 2, 1, 1 }
		}},
		seed
	);
	result.get_radial().back() = T(0);
	return result;
}

/**
 * @brief Two particles of three tilt images each against one volume under
 * two orientations and two shifts, the tilts summed.
 *
 * The batch axes are (particle, tilt, orientation, shift). Every tilt has
 * a transform per orientation and CTF parameters of its own.
 */
template <typename T>
matching_case<T> make_tilt_case(
	std::size_t slice_extent,
	std::size_t volume_extent,
	unsigned seed
)
{
	return matching_case<T>(
		slice_extent,
		volume_extent,
		{{
			{ 2, 1, 2, 2 },
			{ 2, 3, 1, 1 },
			{},
			{ 2, 3, 2, 1 },
			{ 2 },
			{ 2, 3, 1, 1 },
			{}
		}},
		seed
	);
}

/**
 * @brief The last shell whose radial weight is not 0 in any element of the
 * radial weights of a case, or -1.
 */
template <typename T>
std::ptrdiff_t widest_shell_of(const matching_case<T> &data)
{
	const auto shell_count = data.get_slice_extent() / 2 + 1;
	const auto &radial = data.get_radial();
	std::ptrdiff_t result = -1;
	for (std::size_t i = 0; i < radial.size(); ++i)
	{
		if (radial[i] != T(0))
		{
			result = std::max(
				result, static_cast<std::ptrdiff_t>(i % shell_count)
			);
		}
	}
	return result;
}

/**
 * @brief The core of a contiguous slice of @p extent samples.
 */
inline
cpu::operand_core make_matched_slice_core(std::size_t extent)
{
	const auto half_count = extent / 2 + 1;
	return cpu::operand_core(
		2,
		{{ extent, half_count, 1 }},
		{{ static_cast<std::ptrdiff_t>(half_count), 1, 0 }}
	);
}

/**
 * @brief The core of a contiguous volume of @p extent samples.
 */
inline
cpu::operand_core make_matched_volume_core(std::size_t extent)
{
	const auto half_count = extent / 2 + 1;
	return cpu::operand_core(
		3,
		{{ extent, extent, half_count }},
		{{
			static_cast<std::ptrdiff_t>(extent * half_count),
			static_cast<std::ptrdiff_t>(half_count),
			1
		}}
	);
}

/**
 * @brief The element of an operand a batch element of the frame reads.
 *
 * @param batch The batch extents of the operand.
 * @param frame The extents of the frame.
 * @param position The batch element of the frame, an index per axis.
 */
inline
std::size_t matched_element_of(
	const std::vector<std::size_t> &batch,
	const std::vector<std::size_t> &frame,
	const std::vector<std::size_t> &position
)
{
	const auto lead = frame.size() - batch.size();
	std::size_t result = 0;
	for (std::size_t axis = 0; axis < batch.size(); ++axis)
	{
		const auto index = batch[axis] == 1 ? 0 : position[lead + axis];
		result = result * batch[axis] + index;
	}
	return result;
}

/**
 * @brief The prepared form of a contiguous volume of @p extent samples
 * along each axis, as @p extractor reads it.
 */
template <typename T>
cpu::prepared_slice_volume<T> prepare_matched_volume(
	const std::complex<T> *volume,
	std::size_t extent,
	const cpu::slice_extractor<T> &extractor
)
{
	const auto core = make_matched_volume_core(extent);
	cpu::prepared_slice_volume<T> result(extent, extractor.get_guard());
	result.fill(
		volume,
		{{ core.get_stride(0), core.get_stride(1), core.get_stride(2) }},
		cpu::loop_schedule()
	);
	return result;
}

/**
 * @brief Match the slices of a case as the contract states, in double.
 *
 * Every batch element of the frame whose score is not minus infinity adds
 * 2 cross - power to its score. Its slice comes from a slice_extractor
 * with unit radial weights, its transfer from the formula of the CTF, and
 * the two sums from the formulas of the fixture.
 *
 * @return std::vector<double> The scores, laid out as those of the case.
 */
template <typename T>
std::vector<double> reference_scores(
	const matching_case<T> &data,
	const em::gridding_window &window
)
{
	const auto n = data.get_slice_extent();
	const auto h = n / 2 + 1;
	const auto big = data.get_volume_extent();
	const auto volume_size = big * big * (big / 2 + 1);

	std::vector<std::size_t> frame;
	for (std::size_t input = 0; input < matching_input_count; ++input)
	{
		const auto &batch = data.get_batch(input);
		frame.resize(std::max(frame.size(), batch.size()), 1);
		const auto lead = frame.size() - batch.size();
		for (std::size_t axis = 0; axis < batch.size(); ++axis)
		{
			frame[lead + axis] = std::max(frame[lead + axis], batch[axis]);
		}
	}

	const std::vector<std::complex<double>> volumes(
		data.get_volumes().begin(), data.get_volumes().end()
	);
	const std::vector<double> transforms(
		data.get_transforms().begin(), data.get_transforms().end()
	);
	const cpu::slice_extractor<double> extractor(
		window,
		make_matched_slice_core(n),
		make_matched_volume_core(big),
		cpu::operand_core(2, {{ 3, 4, 1 }}, {{ 4, 1, 0 }})
	);
	const cpu::slice_disc disc(n, static_cast<std::ptrdiff_t>(n / 2));
	const double unit_weight = 1.0;

	std::vector<double> result(
		data.get_scores().begin(), data.get_scores().end()
	);
	std::vector<double> sums(result.size(), 0.0);
	std::vector<std::size_t> position(frame.size(), 0);
	const auto element_of = [&] (std::size_t input)
	{
		return matched_element_of(data.get_batch(input), frame, position);
	};
	const auto frame_count = count_elements(frame);
	for (std::size_t element = 0; element < frame_count; ++element)
	{
		auto rest = element;
		for (std::size_t axis = frame.size(); axis-- > 0;)
		{
			position[axis] = rest % frame[axis];
			rest /= frame[axis];
		}

		const auto score = element_of(0);
		if (result[score] == -std::numeric_limits<double>::infinity())
		{
			continue;
		}

		std::vector<std::complex<double>> slice(n * h);
		extractor.extract(
			cpu::loop_schedule(),
			slice.data(),
			prepare_matched_volume(
				volumes.data() + element_of(2) * volume_size, big, extractor
			),
			transforms.data() + element_of(3) * 12,
			&unit_weight,
			0,
			disc
		);

		const auto *image = data.get_images().data() + element_of(1) * n * h;
		const std::vector<std::complex<double>> samples(image, image + n * h);
		const auto *shift = data.get_shifts().data() + element_of(4) * 2;
		const auto *ctf = data.get_parameters().data() + element_of(5) * 4;
		const std::array<double, 4> parameters = {{
			static_cast<double>(ctf[0]),
			static_cast<double>(ctf[1]),
			static_cast<double>(ctf[2]),
			static_cast<double>(ctf[3])
		}};
		const auto *weights = data.get_radial().data() + element_of(6) * h;
		const std::vector<double> radial(weights, weights + h);

		std::vector<double> transfer(n * h);
		for (std::size_t row = 0; row < n; ++row)
		{
			for (std::size_t column = 0; column < h; ++column)
			{
				transfer[row * h + column] = reference_ctf(
					parameters.data(),
					n,
					static_cast<double>(column),
					static_cast<double>(matched_frequency_of(row, n))
				);
			}
		}

		sums[score] +=
			2.0 * reference_match_cross(
				n,
				slice,
				samples,
				transfer,
				radial,
				static_cast<double>(shift[0]),
				static_cast<double>(shift[1])
			) -
			reference_match_power(n, slice, transfer, radial);
	}

	for (std::size_t i = 0; i < result.size(); ++i)
	{
		result[i] += sums[i];
	}
	return result;
}

/**
 * @brief Check that scores are close to those expected.
 *
 * A score expected not to be finite has to be the same value.
 *
 * @param tolerance The largest difference, relative to one plus the
 * magnitude of the expected score.
 */
template <typename T>
void check_scores_close(
	const std::vector<T> &result,
	const std::vector<double> &expected,
	double tolerance
)
{
	REQUIRE( result.size() == expected.size() );
	for (std::size_t i = 0; i < result.size(); ++i)
	{
		INFO( "score " << i );
		const auto value = static_cast<double>(result[i]);
		if (std::isfinite(expected[i]))
		{
			CHECK(
				std::abs(value - expected[i]) <=
				tolerance * (1.0 + std::abs(expected[i]))
			);
		}
		else
		{
			CHECK( std::isnan(value) == std::isnan(expected[i]) );
			CHECK( (std::isnan(value) || value == expected[i]) );
		}
	}
}

/**
 * @brief Whether two lists of scores hold the same bits, taking every NaN
 * as the same value.
 */
template <typename T>
bool identical_scores(const std::vector<T> &left, const std::vector<T> &right)
{
	return std::equal(
		left.begin(),
		left.end(),
		right.begin(),
		right.end(),
		[] (T a, T b)
		{
			return a == b || (std::isnan(a) && std::isnan(b));
		}
	);
}

/**
 * @brief The descriptors of the operands of a case.
 */
template <typename T>
std::vector<operand_descriptor> make_matching_descriptors(
	const matching_case<T> &data
)
{
	std::vector<operand_descriptor> result;
	for (std::size_t input = 0; input < matching_input_count; ++input)
	{
		const auto is_complex = input == 1 || input == 2;
		result.push_back(
			make_descriptor<T>(data.get_extents(input), is_complex)
		);
	}
	return result;
}

/**
 * @brief The prepared forms of the volumes of a case.
 *
 * @param extractor The extractor that reads the forms.
 */
template <typename T>
std::shared_ptr<const cpu::prepared_slice_volume_set<T>>
prepare_matched_volumes(
	const matching_case<T> &data,
	const cpu::slice_extractor<T> &extractor
)
{
	const auto descriptors = make_matching_descriptors(data);
	const cpu::prepared_slice_volumes_source source{
		descriptors[cpu::slice_score_statistic::volume_index],
		extractor.get_guard()
	};
	cpu::prepared_slice_volumes<T> volumes;
	return volumes.read(
		source, data.get_volumes().data(), cpu::loop_schedule()
	);
}

/**
 * @brief Plan operands laid out as the inputs of match_ctf_slices.
 */
inline
cpu::slice_matching_layout_plan make_matching_plan(
	span<const operand_descriptor> outputs,
	span<const operand_descriptor> inputs
)
{
	using statistic_type = cpu::slice_score_statistic;

	const std::array<std::size_t, matching_input_count> core_ranks = {{
		0, 2, 3, 2, 1, 1, 1
	}};
	const std::array<std::size_t, 2> shift_inputs = {{
		statistic_type::shift_index,
		statistic_type::mark_index
	}};
	return cpu::slice_matching_layout_plan(
		outputs,
		inputs,
		make_span(core_ranks),
		statistic_type::image_index,
		statistic_type::volume_index,
		statistic_type::transform_index,
		make_span(shift_inputs)
	);
}

/**
 * @brief Plan the operands of a case, with the scores as the output.
 */
template <typename T>
cpu::slice_matching_layout_plan make_matching_plan(
	const matching_case<T> &data
)
{
	const auto descriptors = make_matching_descriptors(data);
	const std::array<operand_descriptor, 1> outputs = {{ descriptors[0] }};
	return make_matching_plan(make_span(outputs), make_span(descriptors));
}

/**
 * @brief The buffers and descriptors of a case, for a program.
 */
template <typename T>
class matching_operands
{
public:
	/**
	 * @brief Lay out the operands of a case.
	 *
	 * @param data The case.
	 * @param in_place Whether the output is the scores themselves.
	 */
	matching_operands(const matching_case<T> &data, bool in_place)
		: m_count(data.get_scores().size())
		, m_input_descriptors(make_matching_descriptors(data))
		, m_output_descriptors(1, m_input_descriptors[0])
	{
		const auto scores = make_buffer(data.get_scores());
		m_inputs = {
			scores,
			make_buffer(data.get_images()),
			make_buffer(data.get_volumes()),
			make_buffer(data.get_transforms()),
			make_buffer(data.get_shifts()),
			make_buffer(data.get_parameters()),
			make_buffer(data.get_radial())
		};
		m_outputs = {
			in_place ? scores : make_buffer(std::vector<T>(m_count))
		};
	}

	const std::vector<operand_descriptor>& get_output_descriptors() const
	{
		return m_output_descriptors;
	}

	const std::vector<operand_descriptor>& get_input_descriptors() const
	{
		return m_input_descriptors;
	}

	/**
	 * @brief Run a program over the operands.
	 *
	 * @return std::vector<T> The scores.
	 */
	std::vector<T> execute(
		const cpu::cpu_program &program,
		cpu::thread_pool &pool
	) const
	{
		const std::vector<std::shared_ptr<buffer>> scratches;
		const std::vector<content_stamp> input_stamps(m_inputs.size());
		program.execute(
			make_span(m_outputs),
			make_span(m_inputs),
			make_span(input_stamps),
			make_span(scratches),
			pool
		);
		return read_buffer<T>(*m_outputs[0], m_count);
	}

private:
	std::size_t m_count;
	std::vector<operand_descriptor> m_input_descriptors;
	std::vector<operand_descriptor> m_output_descriptors;
	std::vector<std::shared_ptr<buffer>> m_outputs;
	std::vector<std::shared_ptr<const buffer>> m_inputs;
};

} // namespace test
} // namespace rexlib
