// SPDX-License-Identifier: GPL-3.0-only

#include "ctf_2d_launchers.hpp"

#include "../../../numerical/element_types.hpp"
#include "../../../numerical/load_store.hpp"
#include "../../../skeletons/core_map/core_map_binders.hpp"

#include <rexlib/backends/portable/em/parameters/ctf_optics/contrast_transfer_function_2d.hpp> // editorconfig-checker-disable-line
#include <rexlib/em/ops/optics/ctf_2d_operation.hpp>

#include <array>
#include <cstdint>

namespace rexlib
{
namespace cuda
{

namespace
{

/// Evaluates the CTF of every image over its half spectrum.
template <typename Storage>
class ctf_2d_core_map
{
public:
	using compute_type = compute_type_t<Storage>;

	/// The CTF of one image and where its result starts.
	struct map_type
	{
		portable::contrast_transfer_function_2d<compute_type> function;
		char *result;
	};

	ctf_2d_core_map(
		const ctf_2d_launchers::arguments_type &arguments,
		const std::array<void*, 1> &outputs,
		const std::array<const void*, 1> &inputs,
		const std::array<device_core, 1> &output_cores,
		const std::array<device_core, 1> &input_cores
	) noexcept
		: m_coefficients(std::get<0>(arguments))
		, m_extent(static_cast<std::int32_t>(std::get<1>(arguments)))
		, m_first_negative_row((m_extent + 1) / 2)
		, m_result(static_cast<char*>(outputs[0]))
		, m_parameters(static_cast<const char*>(inputs[0]))
		, m_parameter_stride(input_cores[0].get_stride(0))
		, m_row_stride(output_cores[0].get_stride(0))
		, m_column_stride(output_cores[0].get_stride(1))
	{
	}

	/// Build the CTF of the image whose result and parameters start at these
	/// offsets, in bytes.
	__device__ map_type make_map(
		const std::array<std::int64_t, 2> &offsets
	) const noexcept
	{
		const auto *const parameters = m_parameters + offsets[1];
		const auto at = [this, parameters] (std::int64_t i)
		{
			return static_cast<double>(
				load(
					reinterpret_cast<const Storage*>(
						parameters + i * m_parameter_stride
					)
				)
			);
		};
		return map_type{
			portable::contrast_transfer_function_2d<compute_type>(
				m_coefficients,
				at(0),
				at(1),
				at(2),
				at(3)
			),
			m_result + offsets[0]
		};
	}

	/// Evaluate the CTF of an image at the frequency of a position.
	__device__ void operator()(
		const map_type &map,
		const core_walk::position_type &position
	) const noexcept
	{
		const auto row = static_cast<std::int32_t>(position[0]);
		const auto column = static_cast<std::int32_t>(position[1]);
		const auto k_y = static_cast<compute_type>(
			row < m_first_negative_row ? row : row - m_extent
		);
		const auto k_x = static_cast<compute_type>(column);
		store(
			reinterpret_cast<Storage*>(
				map.result + row * m_row_stride + column * m_column_stride
			),
			map.function(k_x, k_y)
		);
	}

private:
	portable::ctf_phase_coefficients m_coefficients;
	std::int32_t m_extent;
	std::int32_t m_first_negative_row;
	char *m_result;
	const char *m_parameters;
	std::int64_t m_parameter_stride;
	std::int64_t m_row_stride;
	std::int64_t m_column_stride;
};

} // anonymous namespace

const ctf_2d_launchers::table_type& ctf_2d_launchers::get() noexcept
{
	static constexpr table_type table = make_core_map_binder_table<
		em::ctf_2d_operation::type_rule_type,
		ctf_2d_core_map,
		arguments_type
	>();
	return table;
}

} // namespace cuda
} // namespace rexlib
