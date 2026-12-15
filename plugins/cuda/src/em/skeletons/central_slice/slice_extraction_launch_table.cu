// SPDX-License-Identifier: GPL-3.0-only

#include "slice_extraction_launchers.hpp"
#include "volume_texture.hpp"

#include "../../../config.hpp"
#include "../../../numerical/element_types.hpp"
#include "../../../numerical/load_store.hpp"
#include "../../../skeletons/core_map/core_map_binders.hpp"

#include <rexlib/backends/portable/em/parameters/gridding_window/box_window.hpp> // editorconfig-checker-disable-line
#include <rexlib/backends/portable/em/parameters/gridding_window/kaiser_bessel_window.hpp> // editorconfig-checker-disable-line
#include <rexlib/backends/portable/em/parameters/gridding_window/triangle_window.hpp> // editorconfig-checker-disable-line
#include <rexlib/backends/portable/em/programs/projection/slice_frame.hpp> // editorconfig-checker-disable-line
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

/// The coordinate of a sample along an axis, as the CPU computes it: the
/// row's base and the column's step in T, the product and the sum each
/// rounded, never contracted.
__device__ inline float add_product(float base, float k, float step) noexcept
{
	return __fadd_rn(base, __fmul_rn(k, step));
}

__device__ inline double add_product(
	double base,
	double k,
	double step
) noexcept
{
	return __dadd_rn(base, __dmul_rn(k, step));
}

/// The element of a prepared volume at the voxel g, offset into its array.
__device__ inline device_complex<float> fetch(
	cudaTextureObject_t texture,
	float x,
	float y,
	float z,
	float /*tag*/
) noexcept
{
	const auto value = tex3D<float2>(texture, x, y, z);
	return device_complex<float>(value.x, value.y);
}

__device__ inline device_complex<double> fetch(
	cudaTextureObject_t texture,
	float x,
	float y,
	float z,
	double /*tag*/
) noexcept
{
	const auto value = tex3D<int4>(texture, x, y, z);
	return device_complex<double>(
		__hiloint2double(value.y, value.x),
		__hiloint2double(value.w, value.z)
	);
}

/**
 * Sums the voxels around K of a prepared volume, each read by a point fetch
 * and weighted by the window.
 *
 * The array holds the planes g_x >= -G as they are, so a sample with a
 * voxel at g_x >= 0 reads them all where they are. One whose voxels all lie
 * below 0 is mirrored: it reads -g and conjugates, except that the voxel
 * g_x = -N / 2 of an even N is the stored plane N / 2 at its own (g_y, g_z),
 * not conjugated.
 */
template <std::int32_t Taps, typename T, typename Window>
__device__ inline device_complex<T> gather(
	cudaTextureObject_t texture,
	const Window &window,
	const T (&K)[3],
	std::int32_t extent
) noexcept
{
	// The tap count is a constant, so that the weights of x and y stay in
	// registers: indexed at run time they would go to the stack. Those of z
	// are worked out in its loop.
	constexpr auto taps = Taps;
	const auto half = extent / 2;
	std::int32_t first[3];
	T weights[2][taps];
#pragma unroll
	for (int axis = 0; axis < 3; ++axis)
	{
		first[axis] = window.get_first_voxel(K[axis]);
	}
#pragma unroll
	for (int axis = 0; axis < 2; ++axis)
	{
#pragma unroll
		for (std::int32_t tap = 0; tap < taps; ++tap)
		{
			weights[axis][tap] = window.get_weight(first[axis], tap, K[axis]);
		}
	}

	const auto mirrored = first[0] + taps - 1 < 0;
	const auto sign = mirrored ? -1 : 1;
	const auto fold = mirrored && extent % 2 == 0;
	const auto guard = static_cast<float>(volume_texture::guard_planes);
	const auto centre = static_cast<float>(half);
	T real(0);
	T imaginary(0);
	// Unrolled in full, a wide window takes so many registers that fewer
	// threads run: z is unrolled only for the box and the triangle.
	constexpr int z_unroll = taps <= 2 ? taps : 1;
#pragma unroll (z_unroll)
	for (std::int32_t tz = 0; tz < taps; ++tz)
	{
		const auto g_z = sign * (first[2] + tz);
		const auto z_weight = window.get_weight(first[2], tz, K[2]);
#pragma unroll
		for (std::int32_t ty = 0; ty < taps; ++ty)
		{
			const auto g_y = sign * (first[1] + ty);
			const auto row_weight = z_weight * weights[1][ty];
#pragma unroll
			for (std::int32_t tx = 0; tx < taps; ++tx)
			{
				const auto g_x = sign * (first[0] + tx);
				// The voxel -N / 2 of a mirrored sample reads (N / 2, g_y,
				// g_z), unconjugated: conjugated twice, at (-y, -z) of the
				// mirror.
				const auto flip = fold && g_x == half;
				auto value = fetch(
					texture,
					static_cast<float>(g_x) + guard + 0.5F,
					static_cast<float>(flip ? -g_y : g_y) + centre + 0.5F,
					static_cast<float>(flip ? -g_z : g_z) + centre + 0.5F,
					T()
				);
				const auto weight = row_weight * weights[0][tx];
				real += weight * value.real();
				imaginary += weight * (flip ? -value.imag() : value.imag());
			}
		}
	}

	return device_complex<T>(real, mirrored ? -imaginary : imaginary);
}

/**
 * Reads a prepared volume of complex64 around K with the weights of the
 * linear window that the hardware applies in one linear fetch, each
 * within 2^-7 of its own on a device that passed coarse_weight_probe.
 *
 * A sample is mirrored as gather mirrors it. A mirrored sample of an even
 * N with a voxel at g_x = -N / 2 reads that voxel unconjugated, which one
 * fetch at -K cannot do, so it takes gather's loop.
 */
__device__ inline device_complex<float> coarse_gather(
	cudaTextureObject_t point,
	cudaTextureObject_t linear,
	const portable::triangle_window &window,
	const float (&K)[3],
	std::int32_t extent
) noexcept
{
	const auto half = extent / 2;
	const auto first = window.get_first_voxel(K[0]);
	const auto mirrored = first + 1 < 0;
	if (mirrored && extent % 2 == 0 && (first == -half || first == -half - 1))
	{
		return gather<2>(point, window, K, extent);
	}

	// Each coordinate rounds once, by the sum, as coarse_weight_probe
	// allows for: the texel of voxel g is centred on g + offset + 1/2.
	const auto sign = mirrored ? -1.0F : 1.0F;
	const auto x_offset =
		static_cast<float>(volume_texture::guard_planes) + 0.5F;
	const auto yz_offset = static_cast<float>(half) + 0.5F;
	const auto value = tex3D<float2>(
		linear,
		__fadd_rn(sign * K[0], x_offset),
		__fadd_rn(sign * K[1], yz_offset),
		__fadd_rn(sign * K[2], yz_offset)
	);
	return device_complex<float>(value.x, mirrored ? -value.y : value.y);
}

/// complex128 has no linear texture: it weighs exactly.
template <typename Window>
__device__ inline device_complex<double> coarse_gather(
	cudaTextureObject_t point,
	cudaTextureObject_t /*linear*/,
	const Window &window,
	const double (&K)[3],
	std::int32_t extent
) noexcept
{
	return gather<2>(point, window, K, extent);
}

/// The window of a kind with a tap count, made from the arguments.
template <typename T, em::gridding_profile Profile, std::int32_t Taps>
struct window_of;

template <typename T>
struct window_of<T, em::gridding_profile::box, 1>
{
	using type = portable::box_window;

	__device__ static type make(const slice_extraction_arguments&) noexcept
	{
		return type();
	}
};

template <typename T>
struct window_of<T, em::gridding_profile::triangle, 2>
{
	using type = portable::triangle_window;

	__device__ static type make(const slice_extraction_arguments&) noexcept
	{
		return type();
	}
};

template <typename T, std::int32_t Taps>
struct window_of<T, em::gridding_profile::kaiser_bessel, Taps>
{
	using type = portable::kaiser_bessel_window<T>;

	__device__ static type make(
		const slice_extraction_arguments &arguments
	) noexcept
	{
		return type(
			static_cast<const T*>(arguments.window_table),
			arguments.step_count,
			static_cast<T>(arguments.scale),
			static_cast<T>(arguments.half_width),
			Taps
		);
	}
};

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
		using window_type = typename window_of<Storage, Profile, Taps>::type;

		/// What a slice reads: its volume, its frame and its phase.
		struct map_type
		{
			char *slice;
			cudaTextureObject_t volume;
			/// The linear texture of the volume, read with coarse weights.
			cudaTextureObject_t linear;
			const char *radial;
			real_type x_step[3];
			double y_step[3];
			portable::half_spectrum_translation<complex_type> phase;
		};

		type(
			const slice_extraction_arguments &arguments,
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
			const portable::slice_frame frame(
				x_row,
				y_row,
				static_cast<double>(m_volume_extent) /
					static_cast<double>(m_slice_extent)
			);
			const auto centre = static_cast<double>(m_slice_extent / 2);

			map_type map;
			map.slice = m_slice + offsets[0];
			const auto *textures = reinterpret_cast<const cudaTextureObject_t*>(
				m_textures + offsets[1]
			);
			map.volume = textures[0];
			map.linear = Coarse ? textures[1] : cudaTextureObject_t();
			map.radial = m_radial + offsets[3];
			for (std::size_t axis = 0; axis < 3; ++axis)
			{
				map.x_step[axis] =
					static_cast<real_type>(frame.get_x_step()[axis]);
				map.y_step[axis] = frame.get_y_step()[axis];
			}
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
		slice_extraction_arguments m_arguments;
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
			const auto window =
				window_of<real_type, Profile, Taps>::make(m_arguments);
			// Beyond this a sample has no voxel within N / 2, which also
			// keeps the voxel indices far from overflowing.
			const auto reach = static_cast<real_type>(
				m_volume_extent / 2 + max_taps
			);
			real_type K[3];
			for (int axis = 0; axis < 3; ++axis)
			{
				const auto base = static_cast<real_type>(
					static_cast<double>(k_y) * map.y_step[axis]
				);
				K[axis] = add_product(
					base,
					static_cast<real_type>(k_x),
					map.x_step[axis]
				);
				if (K[axis] > reach || K[axis] < -reach)
				{
					return complex_type(0, 0);
				}
			}
			if constexpr (Coarse)
			{
				return coarse_gather(
					map.volume,
					map.linear,
					window,
					K,
					m_volume_extent
				);
			}
			else
			{
				return gather<Taps>(map.volume, window, K, m_volume_extent);
			}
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
			typename window_of<float, em::gridding_profile::triangle, 2>::type,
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
