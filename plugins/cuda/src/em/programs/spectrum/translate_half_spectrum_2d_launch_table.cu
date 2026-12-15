// SPDX-License-Identifier: GPL-3.0-only

#include "translate_half_spectrum_2d_launchers.hpp"

#include "../../../numerical/element_types.hpp"
#include "../../../numerical/load_store.hpp"
#include "../../../skeletons/core_map/core_map_binders.hpp"

#include <rexlib/backends/portable/em/programs/spectrum/half_spectrum_translation.hpp> // editorconfig-checker-disable-line
#include <rexlib/backends/portable/em/programs/spectrum/signed_frequency.hpp> // editorconfig-checker-disable-line
#include <rexlib/em/ops/spectrum/translate_half_spectrum_2d_operation.hpp>

#include <array>
#include <cstddef>
#include <cstdint>

namespace rexlib
{
namespace cuda
{

namespace
{

/// Multiplies the half spectrum of every image by the factors of its shift.
template <typename Storage>
class translate_half_spectrum_2d_core_map
{
public:
	using value_type = compute_type_t<Storage>;
	using complex_type = device_complex<value_type>;

	/// The translation of one image and where its operands start.
	struct map_type
	{
		portable::half_spectrum_translation<complex_type> translation;
		char *result;
		const char *spectrum;
	};

	translate_half_spectrum_2d_core_map(
		const translate_half_spectrum_2d_launchers::arguments_type&
			/*arguments*/,
		const std::array<void*, 1> &outputs,
		const std::array<const void*, 2> &inputs,
		const std::array<device_core, 1> &output_cores,
		const std::array<device_core, 2> &input_cores
	) noexcept
		: m_extent(output_cores[0].get_extent(0))
		, m_result(static_cast<char*>(outputs[0]))
		, m_spectrum(static_cast<const char*>(inputs[0]))
		, m_shift(static_cast<const char*>(inputs[1]))
		, m_shift_stride(input_cores[1].get_stride(0))
		, m_result_row_stride(output_cores[0].get_stride(0))
		, m_result_column_stride(output_cores[0].get_stride(1))
		, m_spectrum_row_stride(input_cores[0].get_stride(0))
		, m_spectrum_column_stride(input_cores[0].get_stride(1))
	{
	}

	/// Build the translation of the image whose result, spectrum and shift
	/// start at these offsets, in bytes.
	__device__ map_type make_map(
		const std::array<std::int64_t, 3> &offsets
	) const noexcept
	{
		const auto *const shift =
			reinterpret_cast<const Storage*>(m_shift + offsets[2]);
		const auto *const shift_y = reinterpret_cast<const Storage*>(
			m_shift + offsets[2] + m_shift_stride
		);
		return map_type{
			portable::half_spectrum_translation<complex_type>(
				static_cast<std::size_t>(m_extent),
				static_cast<double>(load(shift)),
				static_cast<double>(load(shift_y))
			),
			m_result + offsets[0],
			m_spectrum + offsets[1]
		};
	}

	/// Translate the element of an image at a position.
	__device__ void operator()(
		const map_type &map,
		const core_walk::position_type &position
	) const noexcept
	{
		const auto row = static_cast<std::int32_t>(position[0]);
		const auto column = static_cast<std::int32_t>(position[1]);
		const auto factor = map.translation(
			column,
			portable::signed_frequency(
				row,
				static_cast<std::int32_t>(m_extent)
			)
		);
		const auto value = load(
			reinterpret_cast<const complex_bits<Storage>*>(
				map.spectrum +
				row * m_spectrum_row_stride +
				column * m_spectrum_column_stride
			)
		);
		// The value times the factor, part by part.
		store(
			reinterpret_cast<complex_bits<Storage>*>(
				map.result +
				row * m_result_row_stride +
				column * m_result_column_stride
			),
			complex_type(
				value.real() * factor.real() - value.imag() * factor.imag(),
				value.real() * factor.imag() + value.imag() * factor.real()
			)
		);
	}

private:
	std::int64_t m_extent;
	char *m_result;
	const char *m_spectrum;
	const char *m_shift;
	std::int64_t m_shift_stride;
	std::int64_t m_result_row_stride;
	std::int64_t m_result_column_stride;
	std::int64_t m_spectrum_row_stride;
	std::int64_t m_spectrum_column_stride;
};

} // anonymous namespace

const translate_half_spectrum_2d_launchers::table_type&
translate_half_spectrum_2d_launchers::get() noexcept
{
	static constexpr table_type table = make_core_map_binder_table<
		em::translate_half_spectrum_2d_operation::type_rule_type,
		translate_half_spectrum_2d_core_map,
		arguments_type
	>();
	return table;
}

} // namespace cuda
} // namespace rexlib
