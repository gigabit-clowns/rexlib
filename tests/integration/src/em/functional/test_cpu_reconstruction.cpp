// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <rexlib/em/functional/reconstruction.hpp>
#include <rexlib/em/ops/parameters/ctf_optics.hpp>
#include <rexlib/em/ops/parameters/gridding_window.hpp>
#include <rexlib/em/functional/spectrum.hpp>

#include "../../functional/fixtures/cpu_execution_context_fixture.hpp"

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

using namespace rexlib;

namespace
{

using extent_list_type = std::vector<std::size_t>;
using complex_type = std::complex<double>;

std::size_t count_of(const extent_list_type &extents)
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
	auto result = empty(
		array_descriptor(
			strided_layout::make_contiguous_layout(make_span(extents)),
			numerical_type_of<T>::value
		),
		memory_resource_affinity::device,
		context
	);
	auto *data = static_cast<T*>(result.get_storage()->get_host_ptr());
	for (std::size_t i = 0; i < values.size(); ++i)
	{
		data[i] = values[i];
	}
	return result;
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
std::vector<T> read_array(const array &values)
{
	std::vector<std::size_t> extents;
	values.get_descriptor().get_layout().get_extents(extents);
	const auto *data =
		static_cast<const T*>(values.get_storage()->get_host_ptr());
	return std::vector<T>(data, data + count_of(extents));
}

/**
 * @brief A cube of random values, (z, y, x) row-major.
 */
std::vector<double> make_volume(std::size_t n, unsigned seed)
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
std::vector<double> project_along_z(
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
std::vector<double> project_along_x(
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
std::vector<double> shift_image(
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
std::vector<double> make_transform(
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
	: public cpu_execution_context_fixture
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
			read_array<complex_type>(numerator),
			read_array<double>(denominator)
		);
	}

	std::vector<complex_type> transform_volume(
		const std::vector<double> &volume,
		std::size_t n
	)
	{
		return read_array<complex_type>(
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
std::array<double, 9> random_rotation(std::mt19937 &engine)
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

} // anonymous namespace

TEST_CASE_METHOD(
	reconstruction_fixture,
	"insert_slices should place the spectrum of a projection along z on the "
	"central plane of the spectrum of the volume",
	"[em_reconstruction][cpu]"
)
{
	const std::size_t n = GENERATE(7, 8);
	INFO( "n = " << n );
	const auto volume = make_volume(n, 11);

	const auto result = insert(
		project_along_z(volume, n),
		{ n, n },
		make_transform(identity, 0, 0),
		{ 3, 4 },
		n,
		em::gridding_window::nearest()
	);

	check_plane_of_spectrum(
		result,
		transform_volume(volume, n),
		n,
		[](std::size_t z, std::size_t, std::size_t) { return z == 0; }
	);
}

TEST_CASE_METHOD(
	reconstruction_fixture,
	"insert_slices should map the image axes through the rows of the "
	"transform",
	"[em_reconstruction][cpu]"
)
{
	// The image x is the volume z and the image y is the volume y, so the
	// projection runs along the volume x and the plane is x = 0.
	const std::size_t n = GENERATE(7, 8);
	INFO( "n = " << n );
	const auto volume = make_volume(n, 12);
	const std::array<double, 9> swap_x_and_z = {{ 0, 0, 1, 0, 1, 0, 1, 0, 0 }};

	const auto result = insert(
		project_along_x(volume, n),
		{ n, n },
		make_transform(swap_x_and_z, 0, 0),
		{ 3, 4 },
		n,
		em::gridding_window::nearest()
	);

	check_plane_of_spectrum(
		result,
		transform_volume(volume, n),
		n,
		[](std::size_t, std::size_t, std::size_t x) { return x == 0; }
	);
}

TEST_CASE_METHOD(
	reconstruction_fixture,
	"insert_slices should undo the shift of a projection given in the "
	"transform",
	"[em_reconstruction][cpu]"
)
{
	const std::size_t n = GENERATE(7, 8);
	INFO( "n = " << n );
	const auto image = project_along_z(make_volume(n, 13), n);

	const auto centred = insert(
		image,
		{ n, n },
		make_transform(identity, 0, 0),
		{ 3, 4 },
		n,
		em::gridding_window::nearest()
	);
	const auto shifted = insert(
		shift_image(image, n, 2, n - 3),
		{ n, n },
		make_transform(identity, 2, -3),
		{ 3, 4 },
		n,
		em::gridding_window::nearest()
	);

	CHECK( shifted.get_denominator() == centred.get_denominator() );
	for (std::size_t i = 0; i < centred.get_numerator().size(); ++i)
	{
		INFO( "element " << i );
		CHECK(
			std::abs(shifted.get_numerator()[i] - centred.get_numerator()[i])
				<= 1e-9
		);
	}
}

TEST_CASE_METHOD(
	reconstruction_fixture,
	"insert_slices should accumulate the half spectrum of a real volume",
	"[em_reconstruction][cpu]"
)
{
	// A voxel whose x frequency is 0, or half an even extent, is the
	// conjugate of the voxel at the opposite y and z.
	const std::size_t n = GENERATE(7, 8);
	INFO( "n = " << n );
	const auto h = n / 2 + 1;
	// A turn of 30 degrees about z, then one about x.
	const auto c = std::sqrt(0.75);
	const std::array<double, 9> tilted = {{
		c, 0.5 * c, 0.25, -0.5, c * c, 0.5 * c, 0, -0.5, c
	}};

	const auto result = insert(
		project_along_z(make_volume(n, 14), n),
		{ n, n },
		make_transform(tilted, 0.75, -1.5),
		{ 3, 4 },
		n,
		em::gridding_window::linear()
	);

	std::vector<std::size_t> own_opposites = { 0 };
	if (n % 2 == 0)
	{
		own_opposites.push_back(n / 2);
	}
	for (const auto x : own_opposites)
	{
		std::size_t received = 0;
		for (std::size_t z = 0; z < n; ++z)
		for (std::size_t y = 0; y < n; ++y)
		{
			const auto index = (z * n + y) * h + x;
			const auto opposite = (((n - z) % n) * n + (n - y) % n) * h + x;
			INFO( "voxel (" << z << ", " << y << ", " << x << ")" );
			CHECK(
				std::abs(
					result.get_numerator()[index] -
					std::conj(result.get_numerator()[opposite])
				) <= 1e-9
			);
			CHECK(
				std::abs(
					result.get_denominator()[index] -
					result.get_denominator()[opposite]
				) <= 1e-12
			);
			if (result.get_denominator()[index] != 0.0)
			{
				++received;
			}
		}
		CHECK( received > n );
	}
}

TEST_CASE_METHOD(
	reconstruction_fixture,
	"insert_slices and the finishing operations should reconstruct a "
	"Gaussian blob from its projections",
	"[em_reconstruction][cpu]"
)
{
	// A Gaussian of width s projects onto a Gaussian of the same width in
	// any direction, so one image serves every orientation.
	const std::size_t n = 16;
	const std::size_t big = 32;
	const double width = 2.0;
	const auto centre = static_cast<double>(n / 2);
	std::vector<double> image(n * n);
	for (std::size_t y = 0; y < n; ++y)
	for (std::size_t x = 0; x < n; ++x)
	{
		const auto dx = static_cast<double>(x) - centre;
		const auto dy = static_cast<double>(y) - centre;
		image[y * n + x] = std::exp(-(dx * dx + dy * dy) / (2 * width * width));
	}

	std::mt19937 engine(14);
	const std::size_t count = 400;
	std::vector<double> transforms;
	for (std::size_t b = 0; b < count; ++b)
	{
		const auto rows = make_transform(random_rotation(engine), 0, 0);
		transforms.insert(transforms.end(), rows.begin(), rows.end());
	}

	const auto window = em::gridding_window::linear();
	const auto result = insert(
		image,
		{ n, n },
		transforms,
		{ count, 3, 4 },
		big,
		window
	);

	// The denominator, floored at a thousandth of the average of its shell,
	// and a quotient of 0 beyond the last shell.
	const extent_list_type volume = { big, big, big / 2 + 1 };
	auto numerator = make_array(context, volume, result.get_numerator());
	const auto denominator =
		make_array(context, volume, result.get_denominator());
	const auto one = make_array(context, { 1 }, std::vector<double>{ 1.0 });
	const auto zero = make_array(context, { 1 }, std::vector<double>{ 0.0 });
	const auto thousandth =
		make_array(context, { 1 }, std::vector<double>{ 1e-3 });
	const auto floor = em::radial_half_spectrum_3d(
		multiply(
			em::half_spectrum_radial_average_3d(denominator, context),
			thousandth,
			context
		),
		big,
		context
	);
	const auto inside = greater(floor, zero, context);
	const auto weights = maximum(denominator, floor, context);
	const auto divisor = where(inside, weights, one, context);

	auto real_part = real(numerator);
	auto imaginary_part = imag(numerator);
	for (auto *part : { &real_part, &imaginary_part })
	{
		divide(*part, divisor, context, part);
		where(inside, *part, zero, context, part);
	}

	auto padded = irfft3(numerator, big, context);
	const auto start = static_cast<std::ptrdiff_t>(big / 2 - n / 2);
	const std::array<dynamic_subscript, 3> box = {{
		slice(start, n, 1), slice(start, n, 1), slice(start, n, 1)
	}};
	const auto reconstruction = read_array<double>(
		em::correct_gridding_3d(
			subarray(padded, make_span(box)),
			window,
			big,
			context
		)
	);

	// The correlation with the blob over the box of the images.
	REQUIRE( reconstruction.size() == n * n * n );
	double product = 0.0;
	double reconstruction_norm = 0.0;
	double blob_norm = 0.0;
	for (std::size_t z = 0; z < n; ++z)
	for (std::size_t y = 0; y < n; ++y)
	for (std::size_t x = 0; x < n; ++x)
	{
		const auto dz = static_cast<double>(z) - centre;
		const auto dy = static_cast<double>(y) - centre;
		const auto dx = static_cast<double>(x) - centre;
		const auto blob = std::exp(
			-(dx * dx + dy * dy + dz * dz) / (2 * width * width)
		);
		const auto value = reconstruction[(z * n + y) * n + x];
		product += value * blob;
		reconstruction_norm += value * value;
		blob_norm += blob * blob;
	}
	const auto correlation =
		product / std::sqrt(reconstruction_norm * blob_norm);

	INFO( "correlation " << correlation );
	CHECK( correlation > 0.99 );
}

TEST_CASE_METHOD(
	reconstruction_fixture,
	"insert_slices should give the same bits for a batch split across calls "
	"into the same accumulators",
	"[em_reconstruction][cpu]"
)
{
	const std::size_t n = 12;
	const std::size_t big = 24;
	const std::size_t count = 40;
	const auto h = n / 2 + 1;
	const extent_list_type volume = { big, big, big / 2 + 1 };

	std::mt19937 engine(15);
	std::uniform_real_distribution<float> unit(-1.0f, 1.0f);
	std::vector<float> images(count * n * n);
	for (auto &value : images)
	{
		value = unit(engine);
	}
	std::vector<float> transforms;
	for (std::size_t b = 0; b < count; ++b)
	{
		for (const auto value : make_transform(random_rotation(engine), 0, 0))
		{
			transforms.push_back(static_cast<float>(value));
		}
	}
	const auto slices =
		rfft2(make_array(context, { count, n, n }, images), context);
	const auto all_transforms =
		make_array(context, { count, 3, 4 }, transforms);
	const auto radial =
		make_array(context, { h }, std::vector<float>(h, 1.0f));
	const auto window = em::gridding_window::linear();

	const auto make_accumulators = [&]()
	{
		return std::make_pair(
			zeros(
				make_descriptor(volume, numerical_type::complex_float32),
				memory_resource_affinity::device,
				context
			),
			zeros(
				make_descriptor(volume, numerical_type::float32),
				memory_resource_affinity::device,
				context
			)
		);
	};

	auto whole = make_accumulators();
	em::insert_slices(
		whole.first,
		whole.second,
		slices,
		all_transforms,
		make_zero_shift<float>(context),
		make_unit_weight<float>(context),
		radial,
		window,
		context,
		&whole.first,
		&whole.second
	);

	auto split = make_accumulators();
	const auto slice_values = read_array<std::complex<float>>(slices);
	const auto half = count / 2;
	for (std::size_t part = 0; part < 2; ++part)
	{
		const std::vector<std::complex<float>> part_slices(
			slice_values.begin() + part * half * n * h,
			slice_values.begin() + (part + 1) * half * n * h
		);
		const std::vector<float> part_transforms(
			transforms.begin() + part * half * 12,
			transforms.begin() + (part + 1) * half * 12
		);
		em::insert_slices(
			split.first,
			split.second,
			make_array(context, { half, n, h }, part_slices),
			make_array(context, { half, 3, 4 }, part_transforms),
			make_zero_shift<float>(context),
			make_unit_weight<float>(context),
			radial,
			window,
			context,
			&split.first,
			&split.second
		);
	}

	CHECK(
		read_array<std::complex<float>>(split.first) ==
		read_array<std::complex<float>>(whole.first)
	);
	CHECK( read_array<float>(split.second) == read_array<float>(whole.second) );
}

TEST_CASE_METHOD(
	reconstruction_fixture,
	"insert_slices should insert every image at every transform it "
	"broadcasts with",
	"[em_reconstruction][cpu]"
)
{
	const std::size_t n = GENERATE(7, 8);
	const std::size_t big = 2 * n;
	const std::size_t image_count = 3;
	const std::size_t transform_count = 2;
	const auto window = em::gridding_window::linear();
	INFO( "n = " << n );

	std::mt19937 engine(29);
	std::uniform_real_distribution<double> unit(-1.0, 1.0);
	std::vector<double> images(image_count * n * n);
	for (auto &value : images)
	{
		value = unit(engine);
	}
	std::vector<double> transforms;
	for (std::size_t r = 0; r < transform_count; ++r)
	{
		const auto transform = make_transform(
			random_rotation(engine), unit(engine), unit(engine)
		);
		transforms.insert(
			transforms.end(), transform.begin(), transform.end()
		);
	}

	const auto together = insert(
		images,
		{ image_count, 1, n, n },
		transforms,
		{ transform_count, 3, 4 },
		big,
		window
	);

	std::vector<complex_type> numerator(together.get_numerator().size());
	std::vector<double> denominator(together.get_denominator().size());
	for (std::size_t i = 0; i < image_count; ++i)
	for (std::size_t r = 0; r < transform_count; ++r)
	{
		const auto one = insert(
			std::vector<double>(
				images.begin() + i * n * n, images.begin() + (i + 1) * n * n
			),
			{ n, n },
			std::vector<double>(
				transforms.begin() + r * 12, transforms.begin() + (r + 1) * 12
			),
			{ 3, 4 },
			big,
			window
		);
		for (std::size_t v = 0; v < numerator.size(); ++v)
		{
			numerator[v] += one.get_numerator()[v];
			denominator[v] += one.get_denominator()[v];
		}
	}

	for (std::size_t v = 0; v < numerator.size(); ++v)
	{
		INFO( "element " << v );
		CHECK( std::abs(together.get_numerator()[v] - numerator[v]) <= 1e-9 );
		CHECK(
			std::abs(together.get_denominator()[v] - denominator[v]) <= 1e-12
		);
	}
}

TEST_CASE_METHOD(
	reconstruction_fixture,
	"insert_slices should give every element of accumulators that repeat "
	"one volume the bits of its own call",
	"[em_reconstruction][cpu]"
)
{
	const std::size_t n = 8;
	const std::size_t big = 12;
	const std::size_t count = 2;
	const auto h = n / 2 + 1;
	const extent_list_type volume = { big, big, big / 2 + 1 };
	const extent_list_type repeated = { count, big, big, big / 2 + 1 };
	const auto voxel_count = count_of(volume);

	std::mt19937 engine(23);
	std::uniform_real_distribution<double> unit(-1.0, 1.0);
	std::vector<complex_type> numerator_values(voxel_count);
	std::vector<double> denominator_values(voxel_count);
	for (std::size_t i = 0; i < voxel_count; ++i)
	{
		numerator_values[i] = complex_type(unit(engine), unit(engine));
		denominator_values[i] = unit(engine);
	}
	std::vector<double> images(count * n * n);
	for (auto &value : images)
	{
		value = unit(engine);
	}
	std::vector<double> transforms;
	for (std::size_t b = 0; b < count; ++b)
	{
		for (const auto value : make_transform(random_rotation(engine), 0, 0))
		{
			transforms.push_back(value);
		}
	}

	const auto numerator = make_array(context, volume, numerator_values);
	const auto denominator = make_array(context, volume, denominator_values);
	const auto slices =
		rfft2(make_array(context, { count, n, n }, images), context);
	const auto radial =
		make_array(context, { h }, std::vector<double>(h, 1.0));
	const auto window = em::gridding_window::linear();

	const auto together = em::insert_slices(
		broadcast_to(numerator, make_span(repeated)),
		broadcast_to(denominator, make_span(repeated)),
		slices,
		make_array(context, { count, 3, 4 }, transforms),
		make_zero_shift<double>(context),
		make_unit_weight<double>(context),
		radial,
		window,
		context
	);
	const auto together_numerator = read_array<complex_type>(together.first);
	const auto together_denominator = read_array<double>(together.second);
	REQUIRE( together_numerator.size() == count * voxel_count );
	REQUIRE( together_denominator.size() == count * voxel_count );

	const auto slice_values = read_array<complex_type>(slices);
	for (std::size_t b = 0; b < count; ++b)
	{
		INFO( "element " << b );
		const std::vector<complex_type> own_slice(
			slice_values.begin() + b * n * h,
			slice_values.begin() + (b + 1) * n * h
		);
		const std::vector<double> own_transform(
			transforms.begin() + b * 12,
			transforms.begin() + (b + 1) * 12
		);
		const auto alone = em::insert_slices(
			numerator,
			denominator,
			make_array(context, { n, h }, own_slice),
			make_array(context, { 3, 4 }, own_transform),
			make_zero_shift<double>(context),
			make_unit_weight<double>(context),
			radial,
			window,
			context
		);
		const auto alone_numerator = read_array<complex_type>(alone.first);
		const auto alone_denominator = read_array<double>(alone.second);

		CHECK(
			std::equal(
				alone_numerator.begin(),
				alone_numerator.end(),
				together_numerator.begin() + b * voxel_count
			)
		);
		CHECK(
			std::equal(
				alone_denominator.begin(),
				alone_denominator.end(),
				together_denominator.begin() + b * voxel_count
			)
		);
	}
}

namespace
{

using count_list_type = std::array<std::size_t, 4>;
using index_list_type = std::vector<std::size_t>;
using complex_list_type = std::vector<complex_type>;

const double case_pixel_size = 1.5;

em::ctf_optics make_optics()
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

std::ostream& operator<<(std::ostream &os, insertion_kind kind)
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
index_list_type all_of(std::size_t count)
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
accumulators make_accumulators(std::size_t element_count, unsigned seed)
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
double measure_gap(const accumulators &a, const accumulators &b)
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

bool have_same_bits(const accumulators &a, const accumulators &b)
{
	return
		a.get_numerator() == b.get_numerator() &&
		a.get_denominator() == b.get_denominator();
}

/**
 * @brief The position of the shifts among the inputs of an insertion.
 */
std::size_t shift_position_of(insertion_kind kind)
{
	return kind == insertion_kind::weighted ? 5 : 4;
}

/**
 * @brief The position of the weights among the inputs of an insertion.
 */
std::size_t weight_position_of(insertion_kind kind)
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
	array make_complex(
		const extent_list_type &extents,
		const complex_list_type &values
	) const
	{
		auto result = empty(
			make_descriptor(
				extents, numerical_type_of<std::complex<T>>::value
			),
			memory_resource_affinity::device,
			context
		);
		auto *data = static_cast<std::complex<T>*>(
			result.get_storage()->get_host_ptr()
		);
		for (std::size_t i = 0; i < values.size(); ++i)
		{
			data[i] = std::complex<T>(
				static_cast<T>(values[i].real()),
				static_cast<T>(values[i].imag())
			);
		}
		return result;
	}

	template <typename T>
	accumulators read_accumulators(
		const array &numerator,
		const array &denominator
	) const
	{
		const auto numerator_values =
			read_array<std::complex<T>>(numerator);
		const auto denominator_values = read_array<T>(denominator);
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

} // anonymous namespace

TEMPLATE_TEST_CASE_METHOD(
	typed_hypothesis_fixture,
	"the insertions should insert a table of images, transforms and shifts "
	"as its hypotheses one by one, each with its shift in its transform "
	"and its weight in its radial weights",
	"[em_reconstruction][cpu]",
	double,
	float
)
{
	const auto kind = GENERATE(
		insertion_kind::plain, insertion_kind::weighted, insertion_kind::ctf
	);
	const std::size_t n = GENERATE(7, 8);
	const auto window = GENERATE(
		em::gridding_window::nearest(),
		em::gridding_window::linear(),
		em::gridding_window::kaiser_bessel(2.0, 9.0)
	);
	// One image and one shift per transform, a table of them, and each of
	// the two into two volumes.
	const auto counts = GENERATE(
		count_list_type{{ 1, 1, 3, 1 }},
		count_list_type{{ 1, 2, 3, 2 }},
		count_list_type{{ 2, 1, 3, 1 }},
		count_list_type{{ 2, 2, 2, 2 }}
	);
	INFO(
		kind << ", n = " << n << ", window " << window.get_profile()
		<< ", counts (" << counts[0] << ", " << counts[1] << ", "
		<< counts[2] << ", " << counts[3] << ")"
	);
	const std::size_t big = 2 * n;
	hypothesis_table table(kind, n, counts, 61);
	table.get_weights()[1] = -0.75;
	const auto initial =
		make_accumulators(counts[0] * big * big * (big / 2 + 1), 62);

	const auto result = this->template insert_table<TestType>(
		table, initial, big, window
	);
	const auto expected = this->template insert_folded<TestType>(
		table, initial, big, window
	);

	const auto tolerance =
		std::is_same<TestType, float>::value ? 2e-4 : 1e-10;
	CHECK( measure_gap(result, expected) < tolerance );
}

TEST_CASE_METHOD(
	hypothesis_fixture,
	"the insertions should not read an image whose weights are all 0, and "
	"should give the other hypotheses the bits of the call without it",
	"[em_reconstruction][cpu]"
)
{
	const auto kind = GENERATE(
		insertion_kind::plain, insertion_kind::weighted, insertion_kind::ctf
	);
	INFO( kind );
	const std::size_t n = 8;
	const std::size_t h = n / 2 + 1;
	const std::size_t big = 16;
	const auto window = em::gridding_window::linear();
	const auto not_a_number = std::numeric_limits<double>::quiet_NaN();
	// Three images at two transforms under two shifts. The weights of the
	// second image are 0, and so is one weight of the first image.
	hypothesis_table table(kind, n, {{ 1, 3, 2, 2 }}, 63);
	std::fill_n(table.get_weights().begin() + 4, 4, 0.0);
	table.get_weights()[1] = 0.0;
	const auto initial = make_accumulators(big * big * (big / 2 + 1), 64);

	const auto expected = insert_table<float>(
		table.select({ 0 }, { 0, 2 }, all_of(2), all_of(2)),
		initial,
		big,
		window
	);

	std::fill_n(
		table.get_slices().begin() + static_cast<std::ptrdiff_t>(n * h),
		n * h,
		complex_type(not_a_number, not_a_number)
	);
	std::fill_n(
		table.get_radial().begin() + static_cast<std::ptrdiff_t>(h),
		h,
		not_a_number
	);
	std::fill_n(
		table.get_extra().begin() +
			static_cast<std::ptrdiff_t>(table.get_extra_size()),
		table.get_extra_size(),
		not_a_number
	);
	const auto result = insert_table<float>(table, initial, big, window);

	CHECK( have_same_bits(result, expected) );
}

TEST_CASE_METHOD(
	hypothesis_fixture,
	"insert_slices should not read a slice whose weight is 0 when every "
	"transform has one slice, and should give the others the bits of the "
	"call without it",
	"[em_reconstruction][cpu]"
)
{
	const std::size_t n = 8;
	const std::size_t h = n / 2 + 1;
	const std::size_t big = 16;
	const auto window = em::gridding_window::linear();
	const auto not_a_number = std::numeric_limits<double>::quiet_NaN();
	// The images, the transforms and the shifts of a table, paired: three
	// slices, each with its transform, its shift and its radial weights.
	hypothesis_table data(insertion_kind::plain, n, {{ 1, 3, 3, 3 }}, 65);
	const std::vector<double> weights = { 1.25, 0.0, -0.5 };
	const auto initial = make_accumulators(big * big * (big / 2 + 1), 66);
	const extent_list_type volume = { big, big, big / 2 + 1 };

	const auto insert_paired = [&](
		const hypothesis_table &slices,
		const std::vector<double> &slice_weights
	)
	{
		const auto count = slice_weights.size();
		const auto result = em::insert_slices(
			make_complex<double>(volume, initial.get_numerator()),
			make_real<double>(volume, initial.get_denominator()),
			make_complex<double>({ count, n, h }, slices.get_slices()),
			make_real<double>({ count, 3, 4 }, slices.get_transforms()),
			make_real<double>({ count, 2 }, slices.get_shifts()),
			make_real<double>({ count }, slice_weights),
			make_real<double>({ count, h }, slices.get_radial()),
			window,
			context
		);
		return read_accumulators<double>(result.first, result.second);
	};

	const auto expected = insert_paired(
		data.select({ 0 }, { 0, 2 }, { 0, 2 }, { 0, 2 }), { 1.25, -0.5 }
	);

	std::fill_n(
		data.get_slices().begin() + static_cast<std::ptrdiff_t>(n * h),
		n * h,
		complex_type(not_a_number, not_a_number)
	);
	std::fill_n(
		data.get_radial().begin() + static_cast<std::ptrdiff_t>(h),
		h,
		not_a_number
	);
	const auto result = insert_paired(data, weights);

	CHECK( have_same_bits(result, expected) );
}

TEST_CASE_METHOD(
	hypothesis_fixture,
	"the insertions should leave the accumulators as they are when every "
	"weight is 0",
	"[em_reconstruction][cpu]"
)
{
	const auto kind = GENERATE(
		insertion_kind::plain, insertion_kind::weighted, insertion_kind::ctf
	);
	const auto counts = GENERATE(
		count_list_type{{ 1, 1, 3, 1 }}, count_list_type{{ 2, 2, 3, 2 }}
	);
	INFO( kind << ", " << counts[1] << " images" );
	const std::size_t big = 16;
	hypothesis_table table(kind, 8, counts, 67);
	std::fill(table.get_weights().begin(), table.get_weights().end(), 0.0);
	const auto initial =
		make_accumulators(counts[0] * big * big * (big / 2 + 1), 68);

	const auto result = insert_table<double>(
		table, initial, big, em::gridding_window::linear()
	);

	CHECK( have_same_bits(result, initial) );
}

TEST_CASE_METHOD(
	hypothesis_fixture,
	"the insertions should give the same bits in place, and for a table "
	"split along its transforms across calls",
	"[em_reconstruction][cpu]"
)
{
	const auto kind = GENERATE(
		insertion_kind::plain, insertion_kind::weighted, insertion_kind::ctf
	);
	INFO( kind );
	const std::size_t big = 16;
	const count_list_type counts = {{ 2, 2, 4, 2 }};
	const auto window = em::gridding_window::linear();
	const hypothesis_table table(kind, 8, counts, 69);
	const auto initial =
		make_accumulators(counts[0] * big * big * (big / 2 + 1), 70);

	const auto whole = insert_table<float>(table, initial, big, window);

	auto inputs = make_inputs<float>(table, initial, big);
	call(kind, inputs, window, true);
	CHECK(
		have_same_bits(read_accumulators<float>(inputs[0], inputs[1]), whole)
	);

	auto split = initial;
	for (const auto &transforms : {
		index_list_type{ 0, 1 }, index_list_type{ 2, 3 }
	})
	{
		split = insert_table<float>(
			table.select(all_of(2), all_of(2), transforms, all_of(2)),
			split,
			big,
			window
		);
	}
	CHECK( have_same_bits(split, whole) );
}

TEST_CASE_METHOD(
	hypothesis_fixture,
	"the insertions should reject shifts and weights of the wrong shape or "
	"precision",
	"[em_reconstruction][cpu]"
)
{
	const auto kind = GENERATE(
		insertion_kind::plain, insertion_kind::weighted, insertion_kind::ctf
	);
	INFO( kind );
	const std::size_t big = 8;
	const auto window = em::gridding_window::linear();
	const hypothesis_table table(kind, 8, {{ 1, 2, 2, 2 }}, 71);
	const auto initial = make_accumulators(big * big * (big / 2 + 1), 72);
	auto inputs = make_inputs<float>(table, initial, big);
	const auto shift_position = shift_position_of(kind);
	const auto weight_position = weight_position_of(kind);
	CHECK_NOTHROW( call(kind, inputs, window, false) );

	SECTION( "shifts without two components" )
	{
		inputs[shift_position] = make_real<float>({ 2, 3 }, {});
		CHECK_THROWS_AS(
			call(kind, inputs, window, false), std::invalid_argument
		);
	}

	SECTION( "shifts that do not broadcast" )
	{
		inputs[shift_position] = make_real<float>({ 3, 2 }, {});
		CHECK_THROWS_AS(
			call(kind, inputs, window, false), std::invalid_argument
		);
	}

	SECTION( "shifts of another precision" )
	{
		inputs[shift_position] = make_real<double>({ 2, 2 }, {});
		CHECK_THROWS_AS(
			call(kind, inputs, window, false), std::invalid_argument
		);
	}

	SECTION( "weights that do not broadcast" )
	{
		inputs[weight_position] = make_real<float>({ 1, 3, 2, 2 }, {});
		CHECK_THROWS_AS(
			call(kind, inputs, window, false), std::invalid_argument
		);
	}

	SECTION( "weights of another precision" )
	{
		inputs[weight_position] = make_real<double>({ 1, 2, 2, 2 }, {});
		CHECK_THROWS_AS(
			call(kind, inputs, window, false), std::invalid_argument
		);
	}

	SECTION( "complex weights" )
	{
		inputs[weight_position] = make_complex<float>({ 1, 2, 2, 2 }, {});
		CHECK_THROWS_AS(
			call(kind, inputs, window, false), std::invalid_argument
		);
	}
}

namespace
{

/**
 * @brief The Fourier transform of the profile of a window at a frequency,
 * 1 at 0.
 */
double window_transform(const em::gridding_window &window, double u)
{
	const double pi = 3.141592653589793;
	const auto sinc = [pi](double x)
	{
		return x == 0.0 ? 1.0 : std::sin(pi * x) / (pi * x);
	};

	switch (window.get_profile())
	{
	case em::gridding_profile::box:
		return sinc(u);
	case em::gridding_profile::triangle:
		return sinc(u) * sinc(u);
	case em::gridding_profile::kaiser_bessel:
		break;
	}

	const auto beta = window.get_shape();
	const auto angle = 2.0 * pi * window.get_half_width() * u;
	const auto argument = beta * beta - angle * angle;
	const auto root = std::sqrt(std::abs(argument));
	const auto value = root == 0.0
		? 1.0
		: (argument > 0.0 ? std::sinh(root) : std::sin(root)) / root;
	return value / (std::sinh(beta) / beta);
}

/**
 * @brief A volume of the given extents divided by the transform of a
 * window, on a grid of the given extent.
 */
std::vector<double> reference_correction(
	const std::vector<double> &volume,
	const extent_list_type &extents,
	const em::gridding_window &window,
	std::size_t grid_extent
)
{
	const auto factor = [&](std::size_t axis, std::size_t index)
	{
		const auto origin = static_cast<double>(extents[axis] / 2);
		const auto offset = static_cast<double>(index) - origin;
		return window_transform(
			window, offset / static_cast<double>(grid_extent)
		);
	};

	std::vector<double> result(volume.size());
	for (std::size_t i = 0; i < extents[0]; ++i)
	for (std::size_t j = 0; j < extents[1]; ++j)
	for (std::size_t k = 0; k < extents[2]; ++k)
	{
		const auto position = (i * extents[1] + j) * extents[2] + k;
		result[position] = volume[position] /
			(factor(0, i) * factor(1, j) * factor(2, k));
	}
	return result;
}

std::vector<double> make_ramp(std::size_t count)
{
	std::vector<double> values(count);
	for (std::size_t i = 0; i < count; ++i)
	{
		values[i] = 1.0 + 0.25 * static_cast<double>(i % 37);
	}
	return values;
}

} // anonymous namespace

TEST_CASE_METHOD(
	reconstruction_fixture,
	"correct_gridding_3d should divide every element by the transform of "
	"the window at its frequency",
	"[em_reconstruction][cpu]"
)
{
	const auto window = GENERATE(
		em::gridding_window::nearest(),
		em::gridding_window::linear(),
		em::gridding_window::kaiser_bessel(2.0, 9.0)
	);
	const extent_list_type extents = { 4, 5, 6 };
	const auto volume = make_ramp(count_of(extents));

	const auto result = read_array<double>(
		em::correct_gridding_3d(
			make_array(context, extents, volume),
			window,
			16,
			context
		)
	);

	const auto expected =
		reference_correction(volume, extents, window, 16);
	REQUIRE( result.size() == expected.size() );
	for (std::size_t i = 0; i < result.size(); ++i)
	{
		INFO( "window " << window.get_profile() << ", element " << i );
		CHECK(
			std::abs(result[i] - expected[i]) <=
			1e-12 * std::abs(expected[i])
		);
	}
}

TEST_CASE_METHOD(
	reconstruction_fixture,
	"correct_gridding_3d should leave the origin of every axis as it is",
	"[em_reconstruction][cpu]"
)
{
	const extent_list_type extents = { 3, 4, 5 };
	std::vector<double> volume(count_of(extents), 1.0);

	const auto result = read_array<double>(
		em::correct_gridding_3d(
			make_array(context, extents, volume),
			em::gridding_window::kaiser_bessel(1.5, 6.0),
			8,
			context
		)
	);

	CHECK( result[(1 * 4 + 2) * 5 + 2] == 1.0 );
	CHECK( result[0] > 1.0 );
}

TEST_CASE_METHOD(
	reconstruction_fixture,
	"correct_gridding_3d should correct every volume of a batch in "
	"float32, into the output it is given",
	"[em_reconstruction][cpu]"
)
{
	const extent_list_type extents = { 2, 6, 6, 6 };
	const auto volume = make_ramp(count_of(extents));
	std::vector<float> input(volume.size());
	std::transform(
		volume.begin(),
		volume.end(),
		input.begin(),
		[](double value) { return static_cast<float>(value); }
	);
	auto out = make_array(
		context, extents, std::vector<float>(volume.size(), -1.0F)
	);

	const auto result = em::correct_gridding_3d(
		make_array(context, extents, input),
		em::gridding_window::linear(),
		12,
		context,
		&out
	);

	CHECK( result.get_storage() == out.get_storage() );
	const auto values = read_array<float>(out);
	for (std::size_t element = 0; element < 2; ++element)
	{
		const auto first = volume.begin() +
			static_cast<std::ptrdiff_t>(element * 216);
		const std::vector<double> single(first, first + 216);
		const auto expected = reference_correction(
			single, { 6, 6, 6 }, em::gridding_window::linear(), 12
		);
		for (std::size_t i = 0; i < 216; ++i)
		{
			const auto value = values[element * 216 + i];
			CHECK( std::abs(value - expected[i]) <= 1e-6 * expected[i] );
		}
	}
}

TEST_CASE_METHOD(
	reconstruction_fixture,
	"correct_gridding_3d should correct the centred crop of a larger "
	"volume",
	"[em_reconstruction][cpu]"
)
{
	const std::size_t big = 12;
	const std::size_t n = 6;
	const auto whole = make_ramp(big * big * big);
	auto padded = make_array(context, { big, big, big }, whole);
	const auto start = static_cast<std::ptrdiff_t>(big / 2 - n / 2);
	const std::array<dynamic_subscript, 3> centre = {{
		slice(start, n, 1), slice(start, n, 1), slice(start, n, 1)
	}};

	const auto result = read_array<double>(
		em::correct_gridding_3d(
			subarray(padded, make_span(centre)),
			em::gridding_window::linear(),
			big,
			context
		)
	);

	std::vector<double> crop;
	for (std::size_t z = 0; z < n; ++z)
	for (std::size_t y = 0; y < n; ++y)
	for (std::size_t x = 0; x < n; ++x)
	{
		const auto offset = static_cast<std::size_t>(start);
		crop.push_back(
			whole[((z + offset) * big + y + offset) * big + x + offset]
		);
	}
	const auto expected = reference_correction(
		crop, { n, n, n }, em::gridding_window::linear(), big
	);
	REQUIRE( result.size() == expected.size() );
	for (std::size_t i = 0; i < result.size(); ++i)
	{
		CHECK( std::abs(result[i] - expected[i]) <= 1e-12 * expected[i] );
	}
}

TEST_CASE_METHOD(
	reconstruction_fixture,
	"correct_gridding_3d should reject an image",
	"[em_reconstruction][cpu]"
)
{
	CHECK_THROWS_AS(
		em::correct_gridding_3d(
			make_array(context, { 4, 4 }, std::vector<double>(16, 1.0)),
			em::gridding_window::linear(),
			8,
			context
		),
		std::invalid_argument
	);
}
