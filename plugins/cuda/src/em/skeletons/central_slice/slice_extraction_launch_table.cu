// SPDX-License-Identifier: GPL-3.0-only

#include "slice_extraction_launchers.hpp"
#include "slice_sample_gather.hpp"

#include "../../../config.hpp"
#include "../../../numerical/element_types.hpp"
#include "../../../numerical/load_store.hpp"
#include "../../../skeletons/core_map/core_map_binders.hpp"

#include <rexlib/backends/portable/em/parameters/gridding_window/triangle_window.hpp> // editorconfig-checker-disable-line
#include <rexlib/backends/portable/em/programs/projection/slice_shell.hpp> // editorconfig-checker-disable-line
#include <rexlib/backends/portable/em/programs/spectrum/half_spectrum_translation.hpp> // editorconfig-checker-disable-line
#include <rexlib/backends/portable/em/programs/spectrum/signed_frequency.hpp> // editorconfig-checker-disable-line
#include <rexlib/em/ops/projection/extract_slices_operation.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <utility>

#include <cuda_runtime.h>

namespace rexlib
{
namespace cuda
{

namespace
{

constexpr int max_taps = static_cast<int>(REXLIB_CUDA_MAX_WINDOW_TAPS);

/// Extracts each element of a slice from a prepared volume, with a window of
/// a kind and a tap count, and for the linear window coarse weights if
/// asked.
template <
	em::gridding_profile Profile,
	std::int32_t Taps,
	bool Coarse = false
>
struct slice_extraction_core_map_of
{
	template <typename Storage>
	class type
	{
	public:
		using real_type = Storage;
		using complex_type = device_complex<Storage>;

		/// What a slice reads: its volume, its frame and its phase.
		struct map_type
		{
			char *slice;
			slice_volume_frame<real_type> frame;
			const char *radial;
			portable::half_spectrum_translation<complex_type> phase;
		};

		type(
			const slice_window_arguments &arguments,
			const std::array<void*, 1> &outputs,
			const std::array<const void*, 3> &inputs,
			const std::array<device_core, 1> &output_cores,
			const std::array<device_core, 3> &input_cores
		) noexcept
			: m_arguments(arguments)
			, m_slice(static_cast<char*>(outputs[0]))
			, m_textures(static_cast<const char*>(inputs[0]))
			, m_transform(static_cast<const char*>(inputs[1]))
			, m_radial(static_cast<const char*>(inputs[2]))
			, m_slice_extent(
				static_cast<std::int32_t>(output_cores[0].get_extent(0))
			)
			, m_volume_extent(
				static_cast<std::int32_t>(input_cores[0].get_extent(0))
			)
			, m_slice_strides{{
				output_cores[0].get_stride(0),
				output_cores[0].get_stride(1)
			}}
			, m_transform_strides{{
				input_cores[1].get_stride(0),
				input_cores[1].get_stride(1)
			}}
			, m_radial_stride(input_cores[2].get_stride(0))
		{
		}

		/// Find the slice, the volume, the transform and the radial weights
		/// at these offsets, in bytes, and make the slice's frame and phase.
		__device__ map_type make_map(
			const std::array<std::int64_t, 4> &offsets
		) const noexcept
		{
			const auto *transform = m_transform + offsets[2];
			const auto at = [&] (int row, int column)
			{
				return static_cast<double>(
					load(
						reinterpret_cast<const real_type*>(
							transform +
							row * m_transform_strides[0] +
							column * m_transform_strides[1]
						)
					)
				);
			};
			const std::array<double, 3> x_row = {{
				at(0, 0), at(0, 1), at(0, 2)
			}};
			const std::array<double, 3> y_row = {{
				at(1, 0), at(1, 1), at(1, 2)
			}};
			const auto centre = static_cast<double>(m_slice_extent / 2);

			map_type map;
			map.slice = m_slice + offsets[0];
			map.frame = make_slice_volume_frame<real_type>(
				reinterpret_cast<const cudaTextureObject_t*>(
					m_textures + offsets[1]
				),
				Coarse,
				x_row,
				y_row,
				m_volume_extent,
				m_slice_extent
			);
			map.radial = m_radial + offsets[3];
			map.phase = portable::half_spectrum_translation<complex_type>(
				static_cast<std::size_t>(m_slice_extent),
				centre + at(0, 3),
				centre + at(1, 3)
			);
			return map;
		}

		/// Extract the element of a slice at a position.
		__device__ void operator()(
			const map_type &map,
			const core_walk::position_type &position
		) const noexcept
		{
			const auto row = static_cast<std::int32_t>(position[0]);
			const auto k_x = static_cast<std::int32_t>(position[1]);
			const auto k_y = portable::signed_frequency(row, m_slice_extent);

			complex_type value(0, 0);
			const auto shell = portable::get_slice_shell(
				m_slice_extent,
				k_x,
				k_y
			);
			if (shell >= 0)
			{
				const auto weight = load(
					reinterpret_cast<const real_type*>(
						map.radial + shell * m_radial_stride
					)
				);
				if (weight != real_type(0))
				{
					value = weight * (
						map.phase(k_x, k_y) * sample(map, k_x, k_y)
					);
				}
			}

			store(
				reinterpret_cast<complex_bits<real_type>*>(
					map.slice +
					row * m_slice_strides[0] +
					k_x * m_slice_strides[1]
				),
				value
			);
		}

	private:
		slice_window_arguments m_arguments;
		char *m_slice;
		const char *m_textures;
		const char *m_transform;
		const char *m_radial;
		std::int32_t m_slice_extent;
		std::int32_t m_volume_extent;
		std::array<std::int64_t, 2> m_slice_strides;
		std::array<std::int64_t, 2> m_transform_strides;
		std::int64_t m_radial_stride;

		/// The volume at the frequency K of the slice frequency k.
		__device__ complex_type sample(
			const map_type &map,
			std::int32_t k_x,
			std::int32_t k_y
		) const noexcept
		{
			return sample_slice_volume<real_type, Profile, Taps, Coarse>(
				m_arguments,
				map.frame,
				m_volume_extent,
				k_x,
				k_y
			);
		}
	};
};

using slice_extraction_rule = em::extract_slices_operation::type_rule_type;

/// The kernels of a window of a kind and a tap count.
template <em::gridding_profile Profile, std::int32_t Taps>
constexpr slice_extraction_launchers::table_type make_table() noexcept
{
	return make_core_map_binder_table<
		slice_extraction_rule,
		slice_extraction_core_map_of<Profile, Taps>::template type,
		slice_extraction_launchers::arguments_type
	>();
}

/// The kernels of the Kaiser-Bessel windows, by tap count from 1.
template <std::int32_t... Taps>
constexpr std::array<slice_extraction_launchers::table_type, sizeof...(Taps)>
make_kaiser_bessel_tables(std::integer_sequence<std::int32_t, Taps...>)
	noexcept
{
	return {{ make_table<em::gridding_profile::kaiser_bessel, Taps + 1>()... }};
}

} // anonymous namespace

const slice_extraction_launchers::table_type&
slice_extraction_launchers::get_coarse() noexcept
{
	static_assert(
		std::is_same<
			typename slice_window_of<float, em::gridding_profile::triangle, 2>::type,
			portable::triangle_window
		>::value,
		"The coarse kernels read with the triangle."
	);
	static constexpr table_type coarse = make_core_map_binder_table<
		slice_extraction_rule,
		slice_extraction_core_map_of<
			em::gridding_profile::triangle,
			2,
			true
		>::template type,
		arguments_type
	>();
	return coarse;
}

const slice_extraction_launchers::table_type*
slice_extraction_launchers::find(
	em::gridding_profile profile,
	std::size_t tap_count
) noexcept
{
	static constexpr table_type box =
		make_table<em::gridding_profile::box, 1>();
	static constexpr table_type triangle =
		make_table<em::gridding_profile::triangle, 2>();
	static constexpr auto kaiser_bessel = make_kaiser_bessel_tables(
		std::make_integer_sequence<std::int32_t, max_taps>()
	);

	switch (profile)
	{
	case em::gridding_profile::box:
		return tap_count == 1 ? &box : nullptr;
	case em::gridding_profile::triangle:
		return tap_count == 2 ? &triangle : nullptr;
	case em::gridding_profile::kaiser_bessel:
	default:
		return tap_count >= 1 && tap_count <= kaiser_bessel.size()
			? &kaiser_bessel[tap_count - 1]
			: nullptr;
	}
}

} // namespace cuda
} // namespace rexlib
