// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "../../fixtures/benchmark_context.hpp"
#include "../../fixtures/make_array.hpp"
#include "../../fixtures/measure.hpp"

#include <rexlib/em/functional/optics.hpp>

#include <rexlib/core/dispatch/execution_context.hpp>
#include <rexlib/core/ndarray/array.hpp>

#include <cstddef>
#include <random>
#include <sstream>
#include <string>
#include <vector>

using namespace rexlib;

namespace
{

using extent_list_type = std::vector<std::size_t>;

std::string describe(const extent_list_type &extents)
{
	std::ostringstream oss;
	for (std::size_t i = 0; i < extents.size(); ++i)
	{
		oss << (i ? "x" : " ") << extents[i];
	}
	return oss.str();
}

/**
 * @brief CTF parameters for a number of images, each with its own defocus.
 */
template <typename T>
array make_ctf_parameters(
	const execution_context &context,
	std::size_t count,
	std::size_t parameter_count
)
{
	std::vector<T> values(count * parameter_count);
	std::mt19937 engine(81);
	std::uniform_real_distribution<double> defocus(5000.0, 30000.0);
	for (std::size_t i = 0; i < count * parameter_count; ++i)
	{
		values[i] = static_cast<T>(
			i % parameter_count < 2 ? defocus(engine) : 0.1
		);
	}
	return make_array(context, { count, parameter_count }, values);
}

} // anonymous namespace

TEST_CASE(
	"CTF of a stack of particles, of a micrograph and of many 1D profiles",
	"[optics]"
)
{
	const auto context = make_benchmark_context();
	const em::ctf_optics optics(300, 2.7, 0.1);

	for (const auto &shape : std::vector<extent_list_type>{
		{ 4096, 128 },
		{ 1, 4096 }
	})
	{
		const auto parameters =
			make_ctf_parameters<float>(context, shape[0], 4);
		array result;
		measure("ctf_2d" + describe(shape), [&]
		{
			return em::ctf_2d(
				parameters,
				shape[1],
				optics,
				1.0,
				context,
				&result
			);
		});
	}

	const auto parameters =
		make_ctf_parameters<float>(context, 100000, 2);
	array result;
	measure("ctf_1d 100000x64", [&]
	{
		return em::ctf_1d(
			parameters,
			64,
			optics,
			1.0,
			context,
			&result
		);
	});
}
