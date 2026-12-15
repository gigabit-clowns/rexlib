// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../../config.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>

#include <array>
#include <cstddef>

#include <cuda_runtime_api.h>

namespace rexlib
{
namespace cuda
{

/**
 * @brief The spectrum of one volume, prepared for slices to be read from:
 * a 3D CUDA array, the textures that read it and the surface that writes
 * it.
 *
 * For a volume of extent N, with h = N / 2 and G = @ref guard_planes, the
 * array has (h + 1 + G) x (2 h + 1) x (2 h + 1) elements, x fastest. The
 * element (i_x, i_y, i_z) holds the voxel g = (i_x - G, i_y - h, i_z - h)
 * of the full spectrum. Its type interleaves the parts of a complex value:
 * `float2` for complex_float32, and `int4`, the four 32-bit halves of the
 * two parts, for complex_float64.
 *
 * Both textures read unnormalised coordinates, and give 0 outside the
 * array (border addressing). The point texture returns the element whose
 * cell holds the coordinate. The linear one, for complex_float32 only,
 * interpolates the eight elements around it in the hardware's fixed point.
 *
 * Its contents are undefined until they are written through the surface.
 */
class volume_texture
{
public:
	/// The planes below g_x = 0 the array holds.
	static constexpr std::size_t guard_planes = REXLIB_CUDA_MAX_WINDOW_TAPS - 1;

	/**
	 * @brief Allocate the array of a volume on a device.
	 *
	 * @param ordinal The device.
	 * @param extent The extent N of the volume. Positive.
	 * @param type complex_float32 or complex_float64.
	 *
	 * @throws std::invalid_argument If @p type is not one of the two.
	 * @throws std::bad_alloc If the device has no memory for the array.
	 * @throws error If the textures or the surface could not be made.
	 */
	volume_texture(int ordinal, std::size_t extent, numerical_type type);
	volume_texture(const volume_texture &other) = delete;
	volume_texture(volume_texture &&other) noexcept;
	~volume_texture();

	volume_texture& operator=(const volume_texture &other) = delete;
	volume_texture& operator=(volume_texture &&other) noexcept;

	/**
	 * @brief Get the number of elements of the array along each axis.
	 *
	 * @param extent The extent N of the volume.
	 * @return std::array<std::size_t, 3> The extents along x, y and z.
	 */
	static std::array<std::size_t, 3> get_shape(std::size_t extent) noexcept;

	/**
	 * @brief Get the array.
	 *
	 * @return cudaArray_t The array, or null once moved from.
	 */
	cudaArray_t get_array() const noexcept;

	/**
	 * @brief Get the surface that writes the array.
	 *
	 * @return cudaSurfaceObject_t The surface, addressed in bytes along x.
	 */
	cudaSurfaceObject_t get_surface() const noexcept;

	/**
	 * @brief Get the texture that reads one element per fetch.
	 *
	 * @return cudaTextureObject_t The texture.
	 */
	cudaTextureObject_t get_point_texture() const noexcept;

	/**
	 * @brief Get the texture that interpolates in the hardware.
	 *
	 * @return cudaTextureObject_t The texture, or 0 for complex_float64.
	 */
	cudaTextureObject_t get_linear_texture() const noexcept;

private:
	int m_ordinal;
	cudaArray_t m_array;
	cudaSurfaceObject_t m_surface;
	cudaTextureObject_t m_point;
	cudaTextureObject_t m_linear;

	void release() noexcept;
};

} // namespace cuda
} // namespace rexlib
