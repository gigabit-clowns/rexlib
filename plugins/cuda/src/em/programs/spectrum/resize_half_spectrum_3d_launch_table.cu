// SPDX-License-Identifier: GPL-3.0-only

#include "resize_half_spectrum_3d_launchers.hpp"

#include "../../../skeletons/core_map/core_map_binders.hpp"

#include <rexlib/backends/portable/em/programs/spectrum/half_spectrum_resize.hpp> // editorconfig-checker-disable-line
#include <rexlib/em/ops/spectrum/resize_half_spectrum_3d_operation.hpp>

#include <array>
#include <cstdint>

namespace rexlib
{
namespace cuda
{

namespace
{

/// Gathers the frequencies of every resized spectrum from the spectrum.
template <typename Storage>
class resize_half_spectrum_3d_core_map
{
public:
	/// Where the result and the spectrum of one volume start.
	struct map_type
	{
		char *result;
		const char *spectrum;
	};

	resize_half_spectrum_3d_core_map(
		const resize_half_spectrum_3d_launchers::arguments_type&
			/*arguments*/,
		const std::array<void*, 1> &outputs,
		const std::array<const void*, 1> &inputs,
		const std::array<device_core, 1> &output_cores,
		const std::array<device_core, 1> &input_cores
	) noexcept
		: m_resized_extent(
			static_cast<std::int32_t>(output_cores[0].get_extent(0))
		)
		, m_spectrum_extent(
			static_cast<std::int32_t>(input_cores[0].get_extent(0))
		)
		, m_column_count(
			portable::get_resized_column_count(
				m_resized_extent,
				m_spectrum_extent
			)
		)
		, m_result(static_cast<char*>(outputs[0]))
		, m_spectrum(static_cast<const char*>(inputs[0]))
		, m_result_plane_stride(output_cores[0].get_stride(0))
		, m_result_row_stride(output_cores[0].get_stride(1))
		, m_result_column_stride(output_cores[0].get_stride(2))
		, m_spectrum_plane_stride(input_cores[0].get_stride(0))
		, m_spectrum_row_stride(input_cores[0].get_stride(1))
		, m_spectrum_column_stride(input_cores[0].get_stride(2))
	{
	}

	/// Locate the volume whose result and spectrum start at these offsets,
	/// in bytes.
	__device__ map_type make_map(
		const std::array<std::int64_t, 2> &offsets
	) const noexcept
	{
		return map_type{m_result + offsets[0], m_spectrum + offsets[1]};
	}

	/// Write the element of a resized spectrum at a position.
	__device__ void operator()(
		const map_type &map,
		const core_walk::position_type &position
	) const noexcept
	{
		const auto plane = static_cast<std::int32_t>(position[0]);
		const auto row = static_cast<std::int32_t>(position[1]);
		const auto column = static_cast<std::int32_t>(position[2]);
		const auto source_plane = portable::get_resized_source_row(
			plane,
			m_resized_extent,
			m_spectrum_extent
		);
		const auto source_row = portable::get_resized_source_row(
			row,
			m_resized_extent,
			m_spectrum_extent
		);
		auto *const result = reinterpret_cast<Storage*>(
			map.result +
			plane * m_result_plane_stride +
			row * m_result_row_stride +
			column * m_result_column_stride
		);
		if (source_plane < 0 || source_row < 0 || column >= m_column_count)
		{
			*result = Storage();
			return;
		}
		*result = *reinterpret_cast<const Storage*>(
			map.spectrum +
			source_plane * m_spectrum_plane_stride +
			source_row * m_spectrum_row_stride +
			column * m_spectrum_column_stride
		);
	}

private:
	std::int32_t m_resized_extent;
	std::int32_t m_spectrum_extent;
	std::int32_t m_column_count;
	char *m_result;
	const char *m_spectrum;
	std::int64_t m_result_plane_stride;
	std::int64_t m_result_row_stride;
	std::int64_t m_result_column_stride;
	std::int64_t m_spectrum_plane_stride;
	std::int64_t m_spectrum_row_stride;
	std::int64_t m_spectrum_column_stride;
};

} // anonymous namespace

const resize_half_spectrum_3d_launchers::table_type&
resize_half_spectrum_3d_launchers::get() noexcept
{
	static constexpr table_type table = make_core_map_binder_table<
		em::resize_half_spectrum_3d_operation::type_rule_type,
		resize_half_spectrum_3d_core_map,
		arguments_type
	>();
	return table;
}

} // namespace cuda
} // namespace rexlib
