// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../skeletons/central_slice/slice_matching_layout.hpp"

#include "../../../loops/device_core.hpp"

#include <rexlib/backends/portable/annotations.hpp>
#include <rexlib/backends/portable/em/parameters/ctf_optics/contrast_transfer_function_2d.hpp> // editorconfig-checker-disable-line
#include <rexlib/backends/portable/em/parameters/ctf_optics/ctf_phase_coefficients.hpp> // editorconfig-checker-disable-line
#include <rexlib/em/parameters/ctf_optics/make_ctf_phase_coefficients.hpp>

#include <cstddef>
#include <cstdint>

namespace rexlib
{
namespace cuda
{

/**
 * @brief The transfer of the images of a matching whose images have a CTF
 * each: c(k), from the four parameters of the image.
 *
 * c is the portable point form, from the coefficients the host derives as
 * the CPU's ctf_transfer derives them.
 *
 * A matching without a transfer would give a policy whose input of the
 * parameters is slice_matching_inputs::none and whose c is 1.
 */
struct ctf_transfer
{
	/// Which input of the matching is which: the scores to add to, the
	/// images, the volumes, the transforms, the shifts, the CTF parameters
	/// and the radial weights.
	static constexpr slice_matching_inputs inputs = { 0, 1, 2, 3, 4, 5, 6 };

	/// What the host derives from the operation: the coefficients of the
	/// phase.
	using parameters_type = portable::ctf_phase_coefficients;

	/**
	 * @brief Derive the parameters of an operation.
	 *
	 * @param operation The operation.
	 * @param extent The extent n of a slice.
	 */
	template <typename Op>
	static parameters_type make_parameters(
		const Op &operation,
		std::size_t extent
	)
	{
		return em::make_ctf_phase_coefficients(
			operation.get_optics(),
			operation.get_pixel_size(),
			extent
		);
	}

	/**
	 * @brief The CTF of one image.
	 */
	template <typename T>
	class image_state
	{
	public:
		/**
		 * @brief Build the CTF of the image from its four parameters.
		 *
		 * @param parameters The parameters of the operation.
		 * @param values The parameters of the image.
		 * @param core Their core, with its stride in bytes.
		 */
		REXLIB_PORTABLE_FUNCTION
		image_state(
			const parameters_type &parameters,
			const char *values,
			const device_core &core
		) noexcept
			: m_function(
				parameters,
				read(values, core, 0),
				read(values, core, 1),
				read(values, core, 2),
				read(values, core, 3)
			)
		{
		}

		/**
		 * @brief Give c at a frequency.
		 */
		REXLIB_PORTABLE_FUNCTION
		T operator()(std::int32_t k_x, std::int32_t k_y) const noexcept
		{
			return m_function(static_cast<T>(k_x), static_cast<T>(k_y));
		}

	private:
		/// The CTF of the image.
		portable::contrast_transfer_function_2d<T> m_function;

		/// Read one of the image's CTF parameters.
		REXLIB_PORTABLE_FUNCTION
		static double read(
			const char *values,
			const device_core &core,
			std::int64_t index
		) noexcept
		{
			return static_cast<double>(*reinterpret_cast<const T*>(
				values + index * core.get_stride(0)
			));
		}
	};
};

} // namespace cuda
} // namespace rexlib
