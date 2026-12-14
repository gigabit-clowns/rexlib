// SPDX-License-Identifier: GPL-3.0-only

#include "correct_gridding_3d_launchers.hpp"

#include "../../../numerical/element_types.hpp"
#include "../../../numerical/load_store.hpp"
#include "../../../skeletons/core_map/core_map_binders.hpp"

#include <rexlib/em/ops/reconstruction/correct_gridding_3d_operation.hpp>

#include <array>
#include <cstdint>

namespace rexlib
{
namespace cuda
{

namespace
{

/// Multiplies every volume by the gridding correction factors of its axes.
template <typename Storage>
class correct_gridding_3d_core_map
{
public:
	/// Where the result and the elements of one volume start.
	struct map_type
	{
		char *result;
		const char *volume;
	};

	correct_gridding_3d_core_map(
		const correct_gridding_3d_launchers::arguments_type &arguments,
		const std::array<void*, 1> &outputs,
		const std::array<const void*, 1> &inputs,
		const std::array<device_core, 1> &output_cores,
		const std::array<device_core, 1> &input_cores
	) noexcept
		: m_z(std::get<0>(arguments))
		, m_y(std::get<1>(arguments))
		, m_x(std::get<2>(arguments))
		, m_result(static_cast<char*>(outputs[0]))
		, m_volume(static_cast<const char*>(inputs[0]))
		, m_result_strides{{
			output_cores[0].get_stride(0),
			output_cores[0].get_stride(1),
			output_cores[0].get_stride(2)
		}}
		, m_volume_strides{{
			input_cores[0].get_stride(0),
			input_cores[0].get_stride(1),
			input_cores[0].get_stride(2)
		}}
	{
	}

	/// Find the volume whose result and elements start at these offsets, in
	/// bytes.
	__device__ map_type make_map(
		const std::array<std::int64_t, 2> &offsets
	) const noexcept
	{
		return map_type{ m_result + offsets[0], m_volume + offsets[1] };
	}

	/// Multiply the element of a volume at a position by its factor.
	__device__ void operator()(
		const map_type &map,
		const core_walk::position_type &position
	) const noexcept
	{
		const auto i = static_cast<std::int64_t>(position[0]);
		const auto j = static_cast<std::int64_t>(position[1]);
		const auto k = static_cast<std::int64_t>(position[2]);
		const auto value = static_cast<double>(
			load(
				reinterpret_cast<const Storage*>(
					map.volume +
					i * m_volume_strides[0] +
					j * m_volume_strides[1] +
					k * m_volume_strides[2]
				)
			)
		);
		const auto factor = (__ldg(m_z + i) * __ldg(m_y + j)) * __ldg(m_x + k);
		store(
			reinterpret_cast<Storage*>(
				map.result +
				i * m_result_strides[0] +
				j * m_result_strides[1] +
				k * m_result_strides[2]
			),
			static_cast<compute_type_t<Storage>>(value * factor)
		);
	}

private:
	const double *m_z;
	const double *m_y;
	const double *m_x;
	char *m_result;
	const char *m_volume;
	std::array<std::int64_t, 3> m_result_strides;
	std::array<std::int64_t, 3> m_volume_strides;
};

} // anonymous namespace

const correct_gridding_3d_launchers::table_type&
correct_gridding_3d_launchers::get() noexcept
{
	static constexpr table_type table = make_core_map_binder_table<
		em::correct_gridding_3d_operation::type_rule_type,
		correct_gridding_3d_core_map,
		arguments_type
	>();
	return table;
}

} // namespace cuda
} // namespace rexlib
