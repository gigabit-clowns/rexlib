// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// The fixture of the reconstruction cases and its helpers, shared by the
// conformance suite and the CPU's cases in the integration suite.

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <rexlib/em/functional/reconstruction.hpp>
#include <rexlib/em/ops/parameters/ctf_optics.hpp>
#include <rexlib/em/ops/parameters/gridding_window.hpp>
#include <rexlib/em/functional/spectrum.hpp>

#include "../../fixtures/conformance_fixture.hpp"

#include <rexlib/core/hardware/memory_resource_affinity.hpp>
#include <rexlib/core/layout/dynamic_subscript.hpp>
#include <rexlib/core/layout/slice.hpp>
#include <rexlib/core/numerical/numerical_type_traits.hpp>
#include <rexlib/functional/arithmetic.hpp>
#include <rexlib/functional/compare.hpp>
#include <rexlib/functional/complex.hpp>
#include <rexlib/functional/creation.hpp>
#include <rexlib/functional/fourier.hpp>
#include <rexlib/functional/reshaping.hpp>
#include <rexlib/functional/selection.hpp>
#include <rexlib/functional/view.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <initializer_list>
#include <cstddef>
#include <limits>
#include <numeric>
#include <ostream>
#include <random>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

namespace rexlib
{
namespace test
{
namespace reconstruction_cases
{

using extent_list_type = std::vector<std::size_t>;
using complex_type = std::complex<double>;

inline std::size_t count_of(const extent_list_type &extents)
{
	std::size_t result = 1;
	for (const auto extent : extents)
	{
		result *= extent;
	}
	return result;
}

template <typename T>
array make_array(
	const execution_context &context,
	const extent_list_type &extents,
	const std::vector<T> &values
)
{
	return upload(
		context,
		array_descriptor(
			strided_layout::make_contiguous_layout(make_span(extents)),
			numerical_type_of<T>::value
		),
		values
	);
}

/**
 * @brief A shift of zero pixels, for every slice of a call.
 */
template <typename T>
array make_zero_shift(const execution_context &context)
{
	return make_array(context, { 2 }, std::vector<T>(2, T(0)));
}

/**
 * @brief A weight of 1, for every slice of a call.
 */
template <typename T>
array make_unit_weight(const execution_context &context)
{
	return make_array(context, {}, std::vector<T>(1, T(1)));
}

template <typename T>
std::vector<T> read_array(
	const execution_context &context,
	const array &values
)
{
	return download<T>(context, values);
}

/**
 * @brief A cube of random values, (z, y, x) row-major.
 */
inline std::vector<double> make_volume(std::size_t n, unsigned seed)
{
	std::mt19937 engine(seed);
	std::uniform_real_distribution<double> unit(-1.0, 1.0);
	std::vector<double> result(n * n * n);
	for (auto &value : result)
	{
		value = unit(engine);
	}
	return result;
}

/**
 * @brief The projection of a cube along z: image(y, x) = sum over z.
 */
inline std::vector<double> project_along_z(
	const std::vector<double> &volume,
	std::size_t n
)
{
	std::vector<double> result(n * n, 0.0);
	for (std::size_t z = 0; z < n; ++z)
	for (std::size_t i = 0; i < n * n; ++i)
	{
		result[i] += volume[z * n * n + i];
	}
	return result;
}

/**
 * @brief The projection of a cube along x, laid out as an image whose x
 * axis is the z axis of the cube: image(y, z) = sum over x.
 */
inline std::vector<double> project_along_x(
	const std::vector<double> &volume,
	std::size_t n
)
{
	std::vector<double> result(n * n, 0.0);
	for (std::size_t z = 0; z < n; ++z)
	for (std::size_t y = 0; y < n; ++y)
	for (std::size_t x = 0; x < n; ++x)
	{
		result[y * n + z] += volume[(z * n + y) * n + x];
	}
	return result;
}

/**
 * @brief Shift an image circularly by (shift_x, shift_y) pixels.
 */
inline std::vector<double> shift_image(
	const std::vector<double> &image,
	std::size_t n,
	std::size_t shift_x,
	std::size_t shift_y
)
{
	std::vector<double> result(n * n);
	for (std::size_t y = 0; y < n; ++y)
	for (std::size_t x = 0; x < n; ++x)
	{
		result[((y + shift_y) % n) * n + (x + shift_x) % n] = image[y * n + x];
	}
	return result;
}

/**
 * @brief A 3x4 transform with a rotation, or any 3x3 matrix, and a shift.
 */
inline std::vector<double> make_transform(
	const std::array<double, 9> &matrix,
	double shift_x,
	double shift_y
)
{
	return {
		matrix[0], matrix[1], matrix[2], shift_x,
		matrix[3], matrix[4], matrix[5], shift_y,
		matrix[6], matrix[7], matrix[8], 0.0
	};
}

const std::array<double, 9> identity = {{ 1, 0, 0, 0, 1, 0, 0, 0, 1 }};

/**
 * @brief The accumulators after one insertion into zeros.
 */
class accumulators
{
public:
	accumulators(
		std::vector<complex_type> numerator,
		std::vector<double> denominator
	)
		: m_numerator(std::move(numerator))
		, m_denominator(std::move(denominator))
	{
	}

	const std::vector<complex_type>& get_numerator() const
	{
		return m_numerator;
	}

	const std::vector<double>& get_denominator() const
	{
		return m_denominator;
	}

private:
	std::vector<complex_type> m_numerator;
	std::vector<double> m_denominator;
};

class reconstruction_fixture
	: public conformance_fixture
{
protected:
	/**
	 * @brief Insert images, through their spectra, into zero accumulators.
	 *
	 * @param images The images, (B, n, n) or (n, n).
	 * @param transforms The transforms, (B, 3, 4).
	 */
	accumulators insert(
		const std::vector<double> &images,
		const extent_list_type &image_extents,
		const std::vector<double> &transforms,
		const extent_list_type &transform_extents,
		std::size_t volume_extent,
		const em::gridding_window &window
	)
	{
		const auto n = image_extents.back();
		const auto h = n / 2 + 1;
		const extent_list_type volume = {
			volume_extent, volume_extent, volume_extent / 2 + 1
		};

		const auto slices =
			rfft2(make_array(context, image_extents, images), context);
		auto numerator = zeros(
			make_descriptor(volume, numerical_type::complex_float64),
			memory_resource_affinity::device,
			context
		);
		auto denominator = zeros(
			make_descriptor(volume, numerical_type::float64),
			memory_resource_affinity::device,
			context
		);

		em::insert_slices(
			numerator,
			denominator,
			slices,
			make_array(context, transform_extents, transforms),
			make_zero_shift<double>(context),
			make_unit_weight<double>(context),
			make_array(context, { h }, std::vector<double>(h, 1.0)),
			window,
			context,
			&numerator,
			&denominator
		);

		return accumulators(
			read_array<complex_type>(context, numerator),
			read_array<double>(context, denominator)
		);
	}

	std::vector<complex_type> transform_volume(
		const std::vector<double> &volume,
		std::size_t n
	)
	{
		return read_array<complex_type>(
			context,
			rfft3(make_array(context, { n, n, n }, volume), context)
		);
	}
};

/**
 * @brief Check that every voxel received either nothing, or once the value
 * of the spectrum of the volume, and that only voxels of a plane did.
 *
 * @param on_plane Whether the stored voxel (z, y, x) lies on the plane.
 */
template <typename OnPlane>
void check_plane_of_spectrum(
	const accumulators &result,
	const std::vector<complex_type> &spectrum,
	std::size_t n,
	const OnPlane &on_plane
)
{
	const auto h = n / 2 + 1;
	std::size_t received = 0;
	for (std::size_t z = 0; z < n; ++z)
	for (std::size_t y = 0; y < n; ++y)
	for (std::size_t x = 0; x < h; ++x)
	{
		const auto index = (z * n + y) * h + x;
		const auto weight = result.get_denominator()[index];
		INFO( "voxel (" << z << ", " << y << ", " << x << ")" );
		if (weight == 0.0)
		{
			CHECK( result.get_numerator()[index] == complex_type(0.0) );
			continue;
		}
		++received;
		CHECK( on_plane(z, y, x) );
		CHECK( weight == 1.0 );
		CHECK(
			std::abs(result.get_numerator()[index] - spectrum[index]) <= 1e-9
		);
	}
	CHECK( received > n );
}

/**
 * @brief A rotation drawn uniformly, from a random unit quaternion.
 */
inline std::array<double, 9> random_rotation(std::mt19937 &engine)
{
	std::normal_distribution<double> normal;
	double w = normal(engine);
	double x = normal(engine);
	double y = normal(engine);
	double z = normal(engine);
	const auto norm = std::sqrt(w * w + x * x + y * y + z * z);
	w /= norm;
	x /= norm;
	y /= norm;
	z /= norm;
	return {{
		1 - 2 * (y * y + z * z), 2 * (x * y - w * z), 2 * (x * z + w * y),
		2 * (x * y + w * z), 1 - 2 * (x * x + z * z), 2 * (y * z - w * x),
		2 * (x * z - w * y), 2 * (y * z + w * x), 1 - 2 * (x * x + y * y)
	}};
}

using count_list_type = std::array<std::size_t, 4>;
using index_list_type = std::vector<std::size_t>;
using complex_list_type = std::vector<complex_type>;

const double case_pixel_size = 1.5;

inline em::ctf_optics make_optics()
{
	return em::ctf_optics(300, 2.7, 0.1);
}

/**
 * @brief Which of the three insertions a table is for.
 */
enum class insertion_kind
{
	plain,
	weighted,
	ctf
};

inline std::ostream& operator<<(std::ostream &os, insertion_kind kind)
{
	switch (kind)
	{
	case insertion_kind::plain: return os << "insert_slices";
	case insertion_kind::weighted: return os << "insert_weighted_slices";
	case insertion_kind::ctf: return os << "insert_ctf_slices";
	}
	return os;
}

/**
 * @brief Every index below a count, in order.
 */
inline index_list_type all_of(std::size_t count)
{
	index_list_type result(count);
	std::iota(result.begin(), result.end(), std::size_t(0));
	return result;
}

/**
 * @brief Copy the blocks of a list that some indices select, in the order
 * of the indices.
 */
template <typename T>
std::vector<T> take_blocks(
	const std::vector<T> &values,
	std::size_t block_size,
	const index_list_type &indices
)
{
	std::vector<T> result;
	for (const auto index : indices)
	{
		const auto first = values.begin() +
			static_cast<std::ptrdiff_t>(index * block_size);
		result.insert(
			result.end(),
			first,
			first + static_cast<std::ptrdiff_t>(block_size)
		);
	}
	return result;
}

/**
 * @brief The inputs of the insertion of a table of hypotheses, in double
 * precision: every image at every transform and shift, into every volume.
 *
 * With K volumes, I images, R transforms and S shifts, the weights have
 * the batch axes (K, I, R, S), the accumulators (K, 1, 1, 1), the slices,
 * the radial weights and the operand of the kind (I, 1, 1), the transforms
 * (R, 1) and the shifts (S). The operand of the kind is the spectrum
 * weights of insert_weighted_slices or the CTF parameters of
 * insert_ctf_slices.
 */
class hypothesis_table
{
public:
	/**
	 * @param kind The insertion the table is for.
	 * @param extent The extent n of an image.
	 * @param counts The numbers K, I, R and S.
	 * @param seed The seed of the random values.
	 */
	hypothesis_table(
		insertion_kind kind,
		std::size_t extent,
		const count_list_type &counts,
		unsigned seed
	)
		: m_kind(kind)
		, m_extent(extent)
		, m_counts(counts)
	{
		const auto h = extent / 2 + 1;
		std::mt19937 engine(seed);
		std::uniform_real_distribution<double> unit(-1.0, 1.0);
		std::uniform_real_distribution<double> positive(0.5, 1.5);

		m_slices.resize(counts[1] * extent * h);
		for (auto &value : m_slices)
		{
			value = complex_type(unit(engine), unit(engine));
		}

		m_extra.resize(counts[1] * get_extra_size());
		if (kind == insertion_kind::weighted)
		{
			for (auto &value : m_extra)
			{
				value = positive(engine);
			}
		}
		for (std::size_t first = 0;
			kind == insertion_kind::ctf && first < m_extra.size();
			first += 4)
		{
			m_extra[first] = 16000.0 + 8000.0 * unit(engine);
			m_extra[first + 1] = 16000.0 + 8000.0 * unit(engine);
			m_extra[first + 2] = unit(engine);
			m_extra[first + 3] = 0.25 * positive(engine);
		}

		for (std::size_t r = 0; r < counts[2]; ++r)
		{
			const auto transform = make_transform(
				random_rotation(engine), unit(engine), unit(engine)
			);
			m_transforms.insert(
				m_transforms.end(), transform.begin(), transform.end()
			);
		}

		m_shifts.resize(counts[3] * 2);
		for (auto &value : m_shifts)
		{
			value = 2.0 * unit(engine);
		}

		m_weights.resize(counts[0] * counts[1] * counts[2] * counts[3]);
		for (auto &value : m_weights)
		{
			value = positive(engine);
		}

		m_radial.resize(counts[1] * h);
		for (auto &value : m_radial)
		{
			value = positive(engine);
		}
	}

	insertion_kind get_kind() const { return m_kind; }
	std::size_t get_extent() const { return m_extent; }
	const count_list_type& get_counts() const { return m_counts; }

	/**
	 * @brief The number of elements of the operand of the kind an image
	 * has.
	 */
	std::size_t get_extra_size() const
	{
		switch (m_kind)
		{
		case insertion_kind::weighted: return m_extent * (m_extent / 2 + 1);
		case insertion_kind::ctf: return 4;
		case insertion_kind::plain: break;
		}
		return 0;
	}

	const complex_list_type& get_slices() const { return m_slices; }
	const std::vector<double>& get_extra() const { return m_extra; }
	const std::vector<double>& get_transforms() const { return m_transforms; }
	const std::vector<double>& get_shifts() const { return m_shifts; }
	const std::vector<double>& get_weights() const { return m_weights; }
	const std::vector<double>& get_radial() const { return m_radial; }
	complex_list_type& get_slices() { return m_slices; }
	std::vector<double>& get_extra() { return m_extra; }
	std::vector<double>& get_transforms() { return m_transforms; }
	std::vector<double>& get_shifts() { return m_shifts; }
	std::vector<double>& get_weights() { return m_weights; }
	std::vector<double>& get_radial() { return m_radial; }

	/**
	 * @brief The table of some of the volumes, images, transforms and
	 * shifts, each in the order given.
	 */
	hypothesis_table select(
		const index_list_type &volumes,
		const index_list_type &images,
		const index_list_type &transforms,
		const index_list_type &shifts
	) const
	{
		const auto h = m_extent / 2 + 1;
		hypothesis_table result(
			m_kind,
			m_extent,
			{{
				volumes.size(), images.size(), transforms.size(), shifts.size()
			}},
			0
		);
		result.m_slices = take_blocks(m_slices, m_extent * h, images);
		result.m_extra = take_blocks(m_extra, get_extra_size(), images);
		result.m_transforms = take_blocks(m_transforms, 12, transforms);
		result.m_shifts = take_blocks(m_shifts, 2, shifts);
		result.m_radial = take_blocks(m_radial, h, images);

		result.m_weights.clear();
		for (const auto k : volumes)
		for (const auto i : images)
		for (const auto r : transforms)
		for (const auto s : shifts)
		{
			result.m_weights.push_back(
				m_weights[
					((k * m_counts[1] + i) * m_counts[2] + r) * m_counts[3] + s
				]
			);
		}
		return result;
	}

private:
	insertion_kind m_kind;
	std::size_t m_extent;
	count_list_type m_counts;
	complex_list_type m_slices;
	std::vector<double> m_extra;
	std::vector<double> m_transforms;
	std::vector<double> m_shifts;
	std::vector<double> m_weights;
	std::vector<double> m_radial;
};

/**
 * @brief Random accumulators of a number of elements.
 */
inline accumulators make_accumulators(std::size_t element_count, unsigned seed)
{
	std::mt19937 engine(seed);
	std::uniform_real_distribution<double> unit(-1.0, 1.0);
	complex_list_type numerator(element_count);
	std::vector<double> denominator(element_count);
	for (std::size_t i = 0; i < element_count; ++i)
	{
		numerator[i] = complex_type(unit(engine), unit(engine));
		denominator[i] = unit(engine);
	}
	return accumulators(std::move(numerator), std::move(denominator));
}

/**
 * @brief The largest difference between the elements of two results.
 */
inline double measure_gap(const accumulators &a, const accumulators &b)
{
	REQUIRE( a.get_numerator().size() == b.get_numerator().size() );
	double result = 0.0;
	for (std::size_t i = 0; i < a.get_numerator().size(); ++i)
	{
		result = std::max(
			result, std::abs(a.get_numerator()[i] - b.get_numerator()[i])
		);
		result = std::max(
			result, std::abs(a.get_denominator()[i] - b.get_denominator()[i])
		);
	}
	return result;
}

inline bool have_same_bits(const accumulators &a, const accumulators &b)
{
	return
		a.get_numerator() == b.get_numerator() &&
		a.get_denominator() == b.get_denominator();
}

/**
 * @brief The position of the shifts among the inputs of an insertion.
 */
inline std::size_t shift_position_of(insertion_kind kind)
{
	return kind == insertion_kind::weighted ? 5 : 4;
}

/**
 * @brief The position of the weights among the inputs of an insertion.
 */
inline std::size_t weight_position_of(insertion_kind kind)
{
	return kind == insertion_kind::plain ? 5 : 6;
}

class hypothesis_fixture
	: public reconstruction_fixture
{
protected:
	template <typename T>
	array make_real(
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
	array make_complex(
		const extent_list_type &extents,
		const complex_list_type &values
	) const
	{
		std::vector<std::complex<T>> elements;
		elements.reserve(values.size());
		for (const auto &value : values)
		{
			elements.push_back(std::complex<T>(
				static_cast<T>(value.real()),
				static_cast<T>(value.imag())
			));
		}
		if (values.empty())
		{
			// A case that needs only the operand's shape gives no values.
			elements.resize(count_of(extents));
		}
		return rexlib::upload(
			context,
			make_descriptor(
				extents, numerical_type_of<std::complex<T>>::value
			),
			elements
		);
	}

	template <typename T>
	accumulators read_accumulators(
		const array &numerator,
		const array &denominator
	) const
	{
		const auto numerator_values =
			read_array<std::complex<T>>(context, numerator);
		const auto denominator_values = read_array<T>(context, denominator);
		return accumulators(
			complex_list_type(
				numerator_values.begin(), numerator_values.end()
			),
			std::vector<double>(
				denominator_values.begin(), denominator_values.end()
			)
		);
	}

	/**
	 * @brief Make the inputs of the insertion of a table, in the order of
	 * its operation.
	 *
	 * @param initial The accumulators of the K volumes.
	 * @param volume_extent The extent N of a volume.
	 */
	template <typename T>
	std::vector<array> make_inputs(
		const hypothesis_table &table,
		const accumulators &initial,
		std::size_t volume_extent
	) const
	{
		const auto n = table.get_extent();
		const auto h = n / 2 + 1;
		const auto &counts = table.get_counts();
		const extent_list_type volume = {
			counts[0], 1, 1, 1,
			volume_extent, volume_extent, volume_extent / 2 + 1
		};
		const auto kind = table.get_kind();

		std::vector<array> inputs;
		inputs.push_back(make_complex<T>(volume, initial.get_numerator()));
		inputs.push_back(make_real<T>(volume, initial.get_denominator()));
		inputs.push_back(
			make_complex<T>({ counts[1], 1, 1, n, h }, table.get_slices())
		);
		if (kind == insertion_kind::weighted)
		{
			inputs.push_back(
				make_real<T>({ counts[1], 1, 1, n, h }, table.get_extra())
			);
		}
		inputs.push_back(
			make_real<T>({ counts[2], 1, 3, 4 }, table.get_transforms())
		);
		inputs.push_back(make_real<T>({ counts[3], 2 }, table.get_shifts()));
		if (kind == insertion_kind::ctf)
		{
			inputs.push_back(
				make_real<T>({ counts[1], 1, 1, 4 }, table.get_extra())
			);
		}
		inputs.push_back(
			make_real<T>(
				{ counts[0], counts[1], counts[2], counts[3] },
				table.get_weights()
			)
		);
		inputs.push_back(
			make_real<T>({ counts[1], 1, 1, h }, table.get_radial())
		);
		return inputs;
	}

	/**
	 * @brief Run the insertion of a kind over its inputs.
	 *
	 * @param in_place Whether the outputs are the accumulators themselves.
	 */
	std::pair<array, array> call(
		insertion_kind kind,
		std::vector<array> &inputs,
		const em::gridding_window &window,
		bool in_place
	) const
	{
		auto *numerator_out = in_place ? &inputs[0] : nullptr;
		auto *denominator_out = in_place ? &inputs[1] : nullptr;
		switch (kind)
		{
		case insertion_kind::weighted:
			return em::insert_weighted_slices(
				inputs[0],
				inputs[1],
				inputs[2],
				inputs[3],
				inputs[4],
				inputs[5],
				inputs[6],
				inputs[7],
				window,
				context,
				numerator_out,
				denominator_out
			);
		case insertion_kind::ctf:
			return em::insert_ctf_slices(
				inputs[0],
				inputs[1],
				inputs[2],
				inputs[3],
				inputs[4],
				inputs[5],
				inputs[6],
				inputs[7],
				window,
				make_optics(),
				case_pixel_size,
				context,
				numerator_out,
				denominator_out
			);
		case insertion_kind::plain:
			break;
		}
		return em::insert_slices(
			inputs[0],
			inputs[1],
			inputs[2],
			inputs[3],
			inputs[4],
			inputs[5],
			inputs[6],
			window,
			context,
			numerator_out,
			denominator_out
		);
	}

	/**
	 * @brief Insert a table into accumulators, in one call.
	 */
	template <typename T>
	accumulators insert_table(
		const hypothesis_table &table,
		const accumulators &initial,
		std::size_t volume_extent,
		const em::gridding_window &window
	) const
	{
		auto inputs = make_inputs<T>(table, initial, volume_extent);
		const auto result = call(table.get_kind(), inputs, window, false);
		return read_accumulators<T>(result.first, result.second);
	}

	/**
	 * @brief Insert the hypotheses of a table into accumulators one call
	 * after another, each without a shift and with a weight of 1.
	 *
	 * The shift of a hypothesis is added to the translation of its
	 * transform, and its weight multiplies its radial weights.
	 */
	template <typename T>
	accumulators insert_folded(
		const hypothesis_table &table,
		const accumulators &initial,
		std::size_t volume_extent,
		const em::gridding_window &window
	) const
	{
		const auto &counts = table.get_counts();
		const auto voxel_count = static_cast<std::ptrdiff_t>(
			volume_extent * volume_extent * (volume_extent / 2 + 1)
		);
		auto numerator = initial.get_numerator();
		auto denominator = initial.get_denominator();
		for (std::size_t k = 0; k < counts[0]; ++k)
		{
			const auto first = static_cast<std::ptrdiff_t>(k) * voxel_count;
			accumulators current(
				complex_list_type(
					numerator.begin() + first,
					numerator.begin() + first + voxel_count
				),
				std::vector<double>(
					denominator.begin() + first,
					denominator.begin() + first + voxel_count
				)
			);
			for (std::size_t i = 0; i < counts[1]; ++i)
			for (std::size_t r = 0; r < counts[2]; ++r)
			for (std::size_t s = 0; s < counts[3]; ++s)
			{
				auto one = table.select({ k }, { i }, { r }, { s });
				one.get_transforms()[3] += one.get_shifts()[0];
				one.get_transforms()[7] += one.get_shifts()[1];
				one.get_shifts() = { 0.0, 0.0 };
				for (auto &value : one.get_radial())
				{
					value *= one.get_weights()[0];
				}
				one.get_weights()[0] = 1.0;
				current = insert_table<T>(one, current, volume_extent, window);
			}
			std::copy(
				current.get_numerator().begin(),
				current.get_numerator().end(),
				numerator.begin() + first
			);
			std::copy(
				current.get_denominator().begin(),
				current.get_denominator().end(),
				denominator.begin() + first
			);
		}
		return accumulators(std::move(numerator), std::move(denominator));
	}
};

template <typename T>
class typed_hypothesis_fixture
	: public hypothesis_fixture
{
};

} // namespace reconstruction_cases
} // namespace test
} // namespace rexlib
