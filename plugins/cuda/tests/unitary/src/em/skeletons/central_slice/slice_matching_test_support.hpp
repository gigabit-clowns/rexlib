// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <em/skeletons/central_slice/slice_matching_launchers.hpp>
#include <em/skeletons/central_slice/slice_matching_program_builder.hpp>

#include <rexlib/core/dispatch/execution_context.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/service_catalog.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/em/ops/parameters/ctf_optics.hpp>
#include <rexlib/em/ops/parameters/gridding_window.hpp>

#include <array>
#include <cstddef>
#include <memory>
#include <random>
#include <vector>

namespace rexlib
{

class program;

namespace cuda
{
namespace matching_test
{

using shape_type = std::vector<std::size_t>;

/// The size of a pixel of the cases, in angstroms.
constexpr double pixel_size = 2.0;

/// The optics of the cases.
em::ctf_optics make_optics();

/// The two real types.
extern const std::array<numerical_type, 2> real_types;

/// A device context of the plugin, through an eager dispatcher.
class matching_context
{
public:
	matching_context();

	const execution_context& get() const noexcept;

private:
	service_catalog m_catalog;
	execution_context m_context;
};

shape_type concatenate(const shape_type &batch, const shape_type &core);

/// Whether a type is of single precision, real or complex.
bool is_single(numerical_type type) noexcept;

/// The complex type of a real type.
numerical_type get_complex_type(numerical_type real_type) noexcept;

/**
 * @brief Make an array in device memory from its values on the host.
 *
 * @param values The real values, or the parts of the complex ones, in
 * row-major order.
 */
array make_device_array(
	const shape_type &extents,
	numerical_type type,
	const std::vector<double> &values,
	const execution_context &context
);

/**
 * @brief Make an array in device memory with values a function gives, each
 * from its index among the real values of the array and a draw in [-1, 1).
 */
template <typename Map>
array make_operand(
	const shape_type &extents,
	numerical_type type,
	std::mt19937 &generator,
	const execution_context &context,
	Map map
)
{
	const auto is_complex =
		type == numerical_type::complex_float32 ||
		type == numerical_type::complex_float64;
	std::size_t count = is_complex ? 2 : 1;
	for (const auto extent : extents)
	{
		count *= extent;
	}
	std::uniform_real_distribution<double> unit(-1.0, 1.0);
	std::vector<double> values(count);
	for (std::size_t i = 0; i < count; ++i)
	{
		values[i] = map(i, unit(generator));
	}
	return make_device_array(extents, type, values, context);
}

/// A program made by hand and what its build says of it.
struct made_program
{
	std::shared_ptr<program> matching;
	std::size_t run_count;
	/// The runs that extract their slices.
	std::size_t extraction_count;
	bool accumulates;
	/// The scratch of the largest run.
	std::size_t run_bytes;
	/// The scratch of the largest run, array by array.
	slice_matching_scratch_sizes scratch;
	/// The runs.
	std::vector<slice_matching_program_run> runs;
};

/// The statistic of a matching as the skeleton takes it.
template <typename Statistic>
slice_matching_statistic make_statistic() noexcept
{
	return {
		Statistic::inputs,
		Statistic::skipping_mark,
		&Statistic::find
	};
}

/**
 * @brief Make the program of a matching with the CTF transfer for some
 * operands, cut by the limits given instead of those of the configuration.
 *
 * The outputs have the shapes of the accumulators the statistic names.
 *
 * @param inputs The inputs, in the order of the operation.
 * @param core_ranks The rank of the core of each input.
 */
made_program make_program(
	const std::vector<array> &inputs,
	span<const std::size_t> core_ranks,
	const slice_matching_statistic &statistic,
	const em::gridding_window &window,
	const slice_matching_limits &limits,
	const execution_context &context
);

/// The bits of the elements of an array, from the device.
std::vector<unsigned char> read_bits(
	const array &values,
	const execution_context &context
);

/**
 * @brief Launch a program by hand and wait for it.
 *
 * @param matching The program.
 * @param inputs The inputs, which nothing writes.
 * @param outputs The outputs, which nothing uses. May be inputs.
 * @param fill What to write over the scratch before the launch.
 * @param context The context of the device.
 * @return std::vector<unsigned char> The bits of the outputs, one after
 * the other.
 */
std::vector<unsigned char> launch(
	const std::shared_ptr<program> &matching,
	const std::vector<array> &inputs,
	const std::vector<const array*> &outputs,
	int fill,
	const execution_context &context
);

/// Launch a program of one output by hand and wait for it.
std::vector<unsigned char> launch(
	const std::shared_ptr<program> &matching,
	const std::vector<array> &inputs,
	const array &output,
	int fill,
	const execution_context &context
);

/// An array of the device with the shape and the type of another.
array make_output(const array &like, const execution_context &context);

/// A copy of an array of the device.
array copy(const array &values, const execution_context &context);

/// The values of some bits of a real type.
std::vector<double> to_values(
	const std::vector<unsigned char> &bits,
	numerical_type type
);

/**
 * @brief Check that two launches gave the same values but for rounding:
 * the same value where the other's is not finite, and otherwise within a
 * part of the largest finite value.
 */
void check_close(
	const std::vector<unsigned char> &bits,
	const std::vector<unsigned char> &expected_bits,
	numerical_type type,
	double relative
);

} // namespace matching_test
} // namespace cuda
} // namespace rexlib
