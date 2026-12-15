// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/em/skeletons/central_slice/prepared_slice_volumes.hpp>

#include <backends/cpu/loops/loop_schedule.hpp>
#include <core/ndarray/content_stamp_source.hpp>

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/dispatch/program_cache.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>

#include "fixtures/slice_extraction_cases.hpp"

#include <array>
#include <complex>
#include <cstddef>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;
using namespace rexlib::test;

namespace
{

using complex_type = std::complex<double>;

const std::size_t form_extent = 4;
const std::size_t volume_size =
	form_extent * form_extent * (form_extent / 2 + 1);

/**
 * @brief The descriptor of a batch of contiguous volumes, starting at an
 * offset.
 */
operand_descriptor describe_volumes(std::size_t count, std::ptrdiff_t offset)
{
	const std::array<std::size_t, 4> extents = {{
		count, form_extent, form_extent, form_extent / 2 + 1
	}};
	const std::array<std::ptrdiff_t, 4> strides = {{
		static_cast<std::ptrdiff_t>(volume_size),
		static_cast<std::ptrdiff_t>(form_extent * (form_extent / 2 + 1)),
		static_cast<std::ptrdiff_t>(form_extent / 2 + 1),
		1
	}};
	return operand_descriptor(
		strided_layout::make_custom_layout(
			make_span(extents), make_span(strides), offset
		),
		numerical_type::complex_float64
	);
}

prepared_slice_volumes_source make_source(
	content_stamp stamp,
	std::size_t guard
)
{
	prepared_slice_volumes_source source{ describe_volumes(1, 0), guard };
	source.volume.set_content_stamp(stamp);
	return source;
}

complex_type stored_at(
	const prepared_slice_volume<double> &volume,
	std::ptrdiff_t y
)
{
	return volume.get_origin()[y * volume.get_row_stride() + 1];
}

} // anonymous namespace

TEST_CASE(
	"prepared_slice_volumes should fill the forms once while the operand "
	"holds what it held",
	"[prepared_slice_volumes]"
)
{
	const auto values = make_half_spectrum(form_extent, 23);
	const content_stamp_source stamps(true);
	prepared_slice_volumes<double> volumes;

	const auto first =
		volumes.read(make_source(stamps.get(), 2), values.data(), loop_schedule());
	const auto second =
		volumes.read(make_source(stamps.get(), 2), values.data(), loop_schedule());

	CHECK( volumes.get_fill_count() == 1 );
	CHECK( first == second );
	CHECK( first->get_guard() == 2 );
}

TEST_CASE(
	"prepared_slice_volumes should fill the forms again once the operand "
	"was written, leaving the forms of the reads before as they were",
	"[prepared_slice_volumes]"
)
{
	auto values = make_half_spectrum(form_extent, 23);
	content_stamp_source stamps(true);
	prepared_slice_volumes<double> volumes;

	const auto before =
		volumes.read(make_source(stamps.get(), 1), values.data(), loop_schedule());
	const auto held = stored_at(before->find(0), 1);
	values[1] = complex_type(50, 60);
	stamps.renew();
	const auto after =
		volumes.read(make_source(stamps.get(), 1), values.data(), loop_schedule());

	CHECK( volumes.get_fill_count() == 2 );
	CHECK( before != after );
	CHECK( stored_at(before->find(0), 1) == held );
	CHECK( stored_at(after->find(0), 0) != stored_at(before->find(0), 0) );
}

TEST_CASE(
	"prepared_slice_volumes should fill the forms of an operand of unknown "
	"contents at every read",
	"[prepared_slice_volumes]"
)
{
	const auto values = make_half_spectrum(form_extent, 23);
	prepared_slice_volumes<double> volumes;

	volumes.read(make_source(content_stamp(), 1), values.data(), loop_schedule());
	volumes.read(make_source(content_stamp(), 1), values.data(), loop_schedule());

	CHECK( volumes.get_fill_count() == 2 );
}

TEST_CASE(
	"prepared_slice_volumes should read forms with as many guard planes or "
	"more, and fill again for more",
	"[prepared_slice_volumes]"
)
{
	const auto values = make_half_spectrum(form_extent, 23);
	const content_stamp_source stamps(true);
	prepared_slice_volumes<double> volumes;

	volumes.read(make_source(stamps.get(), 3), values.data(), loop_schedule());
	const auto fewer =
		volumes.read(make_source(stamps.get(), 1), values.data(), loop_schedule());
	CHECK( volumes.get_fill_count() == 1 );
	CHECK( fewer->get_guard() == 3 );

	const auto more =
		volumes.read(make_source(stamps.get(), 4), values.data(), loop_schedule());
	CHECK( volumes.get_fill_count() == 2 );
	CHECK( more->get_guard() == 4 );
}

TEST_CASE(
	"prepared_slice_volumes should prepare each volume of the operand, by "
	"where it starts",
	"[prepared_slice_volumes]"
)
{
	const auto first = make_half_spectrum(form_extent, 29);
	const auto second = make_half_spectrum(form_extent, 31);
	const std::ptrdiff_t offset = 3;
	const std::ptrdiff_t second_offset =
		offset + static_cast<std::ptrdiff_t>(volume_size);
	std::vector<complex_type> operand(3 + 2 * volume_size);
	std::copy(first.begin(), first.end(), operand.begin() + offset);
	std::copy(
		second.begin(),
		second.end(),
		operand.begin() + second_offset
	);
	const content_stamp_source stamps(true);
	prepared_slice_volumes_source source{ describe_volumes(2, offset), 1 };
	source.volume.set_content_stamp(stamps.get());
	prepared_slice_volumes<double> volumes;

	const auto forms = volumes.read(source, operand.data(), loop_schedule());

	const auto expected_first = make_prepared_volume(first, form_extent, 1);
	const auto expected_second = make_prepared_volume(second, form_extent, 1);
	for (std::ptrdiff_t y = -2; y <= 2; ++y)
	{
		CHECK(
			stored_at(forms->find(offset), y) ==
			stored_at(expected_first, y)
		);
		CHECK(
			stored_at(forms->find(second_offset), y) ==
			stored_at(expected_second, y)
		);
	}
}

TEST_CASE(
	"find_prepared_slice_volumes should share the prepared volumes of a "
	"cache by real type, and give its own to a caller with no cache",
	"[prepared_slice_volumes]"
)
{
	program_cache cache(8);

	const auto first = find_prepared_slice_volumes<double>(&cache);
	const auto second = find_prepared_slice_volumes<double>(&cache);
	const auto single = find_prepared_slice_volumes<float>(&cache);
	const auto own = find_prepared_slice_volumes<double>(nullptr);

	CHECK( first == second );
	CHECK( static_cast<const void*>(single.get()) !=
		static_cast<const void*>(first.get()) );
	CHECK( own != first );
}
