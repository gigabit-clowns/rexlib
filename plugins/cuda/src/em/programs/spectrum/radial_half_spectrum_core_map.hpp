// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// Device code: included by `.cu` files only.

#include "../../../loops/core_walk.hpp"
#include "../../../loops/device_core.hpp"
#include "../../../numerical/element_types.hpp"
#include "../../../numerical/load_store.hpp"

#include <rexlib/backends/portable/em/programs/spectrum/half_spectrum_frequencies.hpp> // editorconfig-checker-disable-line
#include <rexlib/backends/portable/numerical/rounded_square_root.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <tuple>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Spreads the profile of every batch element over its half
 * spectrum: the core map of radial_half_spectrum_2d and
 * radial_half_spectrum_3d.
 *
 * The map of a batch element is where its spectrum and its profile start.
 * An element takes the element of the profile at the shell of its
 * frequency, `portable::rounded_square_root` of the sum of the squared
 * frequencies of its position in 64 bit integers, and 0 beyond the last
 * shell: a gather.
 *
 * @tparam Rank The number of axes of the half spectrum, 2 or 3.
 */
template <std::size_t Rank>
struct radial_half_spectrum_core_map
{
	/// A template over the storage type, as @ref bind_core_map takes it.
	template <typename Storage>
	class type
	{
	public:
		/// Where the spectrum and the profile of a batch element start.
		struct map_type
		{
			char *spectrum;
			const char *profile;
		};

		type(
			const std::tuple<>& /*arguments*/,
			const std::array<void*, 1> &outputs,
			const std::array<const void*, 1> &inputs,
			const std::array<device_core, 1> &output_cores,
			const std::array<device_core, 1> &input_cores
		) noexcept
			: m_frequencies(
				static_cast<std::size_t>(output_cores[0].get_extent(0))
			)
			, m_spectrum(static_cast<char*>(outputs[0]))
			, m_profile(static_cast<const char*>(inputs[0]))
			, m_profile_stride(input_cores[0].get_stride(0))
		{
			for (std::size_t axis = 0; axis < Rank; ++axis)
			{
				m_strides[axis] = output_cores[0].get_stride(axis);
			}
		}

		/// Find where the spectrum and the profile of a batch element
		/// start, from their offsets in bytes.
		__device__ map_type make_map(
			const std::array<std::int64_t, 2> &offsets
		) const noexcept
		{
			return map_type{m_spectrum + offsets[0], m_profile + offsets[1]};
		}

		/// Write the element of a batch element at a position.
		__device__ void operator()(
			const map_type &map,
			const core_walk::position_type &position
		) const noexcept
		{
			const auto last = static_cast<std::uint64_t>(position[Rank - 1]);
			std::uint64_t squared_radius = last * last;
			std::int64_t offset = 0;
			for (std::size_t axis = 0; axis < Rank; ++axis)
			{
				if (axis + 1 < Rank)
				{
					squared_radius += m_frequencies.square_frequency(
						position[axis]
					);
				}
				offset += static_cast<std::int64_t>(position[axis]) *
					m_strides[axis];
			}

			const auto shell = portable::rounded_square_root(squared_radius);
			auto value = compute_type_t<Storage>(0);
			if (shell < m_frequencies.get_shell_count())
			{
				value = load(
					reinterpret_cast<const Storage*>(
						map.profile +
						static_cast<std::int64_t>(shell) * m_profile_stride
					)
				);
			}
			store(reinterpret_cast<Storage*>(map.spectrum + offset), value);
		}

	private:
		portable::half_spectrum_frequencies m_frequencies;
		char *m_spectrum;
		const char *m_profile;
		std::int64_t m_profile_stride;
		std::array<std::int64_t, Rank> m_strides = {};
	};
};

} // namespace cuda
} // namespace rexlib
