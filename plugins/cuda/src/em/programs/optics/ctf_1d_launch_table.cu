// SPDX-License-Identifier: GPL-3.0-only

#include "ctf_1d_launchers.hpp"

#include "../../../numerical/element_types.hpp"
#include "../../../numerical/load_store.hpp"
#include "../../../skeletons/core_map/core_map_binders.hpp"

#include <rexlib/backends/portable/em/parameters/ctf_optics/contrast_transfer_function_1d.hpp> // editorconfig-checker-disable-line
#include <rexlib/em/ops/optics/ctf_1d_operation.hpp>

#include <array>
#include <cstdint>

namespace rexlib
{
namespace cuda
{

namespace
{

/// Evaluates the CTF of every signal over its half spectrum.
template <typename Storage>
class ctf_1d_core_map
{
public:
	using compute_type = compute_type_t<Storage>;

	/// The CTF of one signal and where its result starts.
	struct map_type
	{
		portable::contrast_transfer_function_1d<compute_type> function;
		char *result;
	};

	ctf_1d_core_map(
		const ctf_1d_launchers::arguments_type &arguments,
		const std::array<void*, 1> &outputs,
		const std::array<const void*, 1> &inputs,
		const std::array<device_core, 1> &output_cores,
		const std::array<device_core, 1> &input_cores
	) noexcept
		: m_coefficients(std::get<0>(arguments))
		, m_result(static_cast<char*>(outputs[0]))
		, m_parameters(static_cast<const char*>(inputs[0]))
		, m_parameter_stride(input_cores[0].get_stride(0))
		, m_frequency_stride(output_cores[0].get_stride(0))
	{
	}

	/// Build the CTF of the signal whose result and parameters start at
	/// these offsets, in bytes.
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
			portable::contrast_transfer_function_1d<compute_type>(
				m_coefficients,
				at(0),
				at(1)
			),
			m_result + offsets[0]
		};
	}

	/// Evaluate the CTF of a signal at the frequency of a position.
	__device__ void operator()(
		const map_type &map,
		const core_walk::position_type &position
	) const noexcept
	{
		const auto k = position[0];
		store(
			reinterpret_cast<Storage*>(
				map.result + static_cast<std::int64_t>(k) * m_frequency_stride
			),
			map.function(static_cast<compute_type>(k))
		);
	}

private:
	portable::ctf_phase_coefficients m_coefficients;
	char *m_result;
	const char *m_parameters;
	std::int64_t m_parameter_stride;
	std::int64_t m_frequency_stride;
};

} // anonymous namespace

const ctf_1d_launchers::table_type& ctf_1d_launchers::get() noexcept
{
	static constexpr table_type table = make_core_map_binder_table<
		em::ctf_1d_operation::type_rule_type,
		ctf_1d_core_map,
		arguments_type
	>();
	return table;
}

} // namespace cuda
} // namespace rexlib
