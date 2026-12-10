// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "differential/check_agreement.hpp"
#include "differential/differential_case.hpp"
#include "differential/differential_run.hpp"
#include "differential/operand_placement.hpp"
#include "differential/placement_assignment.hpp"
#include "differential/placement_sweep.hpp"
#include "differential/tolerance.hpp"
#include "test_fixture.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/numerical/scalar_value.hpp>
#include <rexlib/core/operation/operand_specification.hpp>
#include <rexlib/core/operation/operation.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/ops/creation/arange_operation.hpp>
#include <rexlib/ops/creation/linspace_operation.hpp>

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

using namespace rexlib;
using rexlib::cuda::differential_case;
using rexlib::cuda::differential_run;
using rexlib::cuda::operand_placement;
using rexlib::cuda::placement_assignment;

namespace
{

using placement_layout = operand_placement::layout;
using placement_memory = operand_placement::memory;

constexpr auto type_count = static_cast<std::size_t>(numerical_type::count);

/// More samples than the grid of a launch has threads, so that a thread
/// takes several.
constexpr std::size_t long_count = std::size_t(1) << 17;

/// The memories of the device's context; a sequence does not reach the
/// CPU's.
const std::vector<placement_memory> device_memories = {
	placement_memory::device,
	placement_memory::host,
};

/// The counts of the sequences that sweep the layouts: none, one, the two
/// ends alone, and some between them.
const std::vector<std::size_t> swept_counts = { 0, 1, 2, 7 };

/// A family of sequences, one per count, with what its samples are compared
/// relative to.
///
/// A sample is a start plus a multiple of a spacing. The device contracts
/// that sum into a fused one where the CPU rounds the product first (see
/// cuda-conventions.md), so that two samples differ by a rounding of the
/// product, however small their sum is: the bound is relative to the
/// magnitude of the terms, not to the sample.
struct sequence_family
{
	std::string name;
	std::function<std::shared_ptr<const operation>(std::size_t)> make_operation;
	std::function<double(std::size_t)> get_magnitude;
	bool is_complex;
};

/// Make the family of the sequences of arange from a start with a step.
///
/// With i the index, s the step, a the start and u half an epsilon, the CPU
/// stores fl(a + fl(i s)) and the device fl(a + i s) or the same: they
/// differ by at most u |i s| + u |a + fl(i s)| + u |a + i s|, which is
/// below 3 u, 1.5 epsilons, of the largest of |i s| and |a + i s|. Half
/// precision is computed in single on both sides and rounded once, which
/// adds a rounding of the sample in half precision: 1 epsilon. Neither
/// |i s| nor |a + i s| exceeds the largest of |a|, |(n - 1) s| and
/// |a + (n - 1) s| in a sequence of n samples.
sequence_family make_arange_family(
	std::string name,
	const scalar_value &start,
	const scalar_value &step
)
{
	const auto first = scalar_value_cast<double>(start);
	const auto spacing = scalar_value_cast<double>(step);
	return {
		std::move(name),
		[start, step] (std::size_t count)
		{
			return std::make_shared<ops::arange_operation>(start, step, count);
		},
		[first, spacing] (std::size_t count)
		{
			const auto span =
				static_cast<double>(std::max<std::size_t>(count, 1) - 1) *
				spacing;
			return std::max(
				{ std::abs(first), std::abs(span), std::abs(first + span) }
			);
		},
		false,
	};
}

/// Make the family of the sequences of linspace between two ends.
///
/// A real sample is that of arange with the spacing both sides compute
/// alike, on the host: it stays between the ends, and its multiple of the
/// spacing within their difference. The spacing of a complex sequence is a
/// quotient of complex values, a part of which libcu++ computes with three
/// roundings where the host's library rounds once, so the spacings differ
/// by up to 4 u of a part. A multiple of them then differs by that and by
/// the rounding of the product on each side, 6 u, and the sample by the
/// rounding of its sum on each side: 8 u, 4 epsilons, of the largest that
/// a part of an end or of their difference is. The moduli of the
/// differences are bounded with the modulus of those largest parts.
sequence_family make_linspace_family(
	std::string name,
	const scalar_value &start,
	const scalar_value &stop,
	bool endpoint,
	bool is_complex
)
{
	const auto first = scalar_value_cast<std::complex<double>>(start);
	const auto last = scalar_value_cast<std::complex<double>>(stop);
	const auto largest_real = std::max(
		{
			std::abs(first.real()),
			std::abs(last.real()),
			std::abs(last.real() - first.real()),
		}
	);
	const auto largest_imaginary = std::max(
		{
			std::abs(first.imag()),
			std::abs(last.imag()),
			std::abs(last.imag() - first.imag()),
		}
	);
	const auto magnitude = std::hypot(largest_real, largest_imaginary);
	return {
		std::move(name),
		[start, stop, endpoint] (std::size_t count)
		{
			return std::make_shared<ops::linspace_operation>(
				start,
				stop,
				count,
				endpoint
			);
		},
		[magnitude] (std::size_t /*count*/)
		{
			return magnitude;
		},
		is_complex,
	};
}

/// The families of arange: from parameters stored as integers, which every
/// type takes, an unsigned one modulo its range; and from parameters with a
/// fraction, whose samples cross zero. A type converts them as the CPU
/// does.
std::vector<sequence_family> make_arange_families(bool with_fractions)
{
	std::vector<sequence_family> result = {
		make_arange_family(
			"from 3 by 2",
			scalar_value(std::int32_t(3)),
			scalar_value(std::uint8_t(2))
		),
		make_arange_family(
			"from 100 by -7",
			scalar_value(std::int64_t(100)),
			scalar_value(std::int8_t(-7))
		),
		make_arange_family(
			"from 2.75 by 1.5",
			scalar_value(2.75),
			scalar_value(1.5F)
		),
	};
	if (with_fractions)
	{
		result.push_back(
			make_arange_family(
				"from -1 by a third",
				scalar_value(-1.0),
				scalar_value(1.0 / 3.0)
			)
		);
		result.push_back(
			make_arange_family(
				"from 0.7 by -0.001",
				scalar_value(0.7F),
				scalar_value(-0.001)
			)
		);
	}

	return result;
}

/// The families of linspace: between real ends, with and without the last
/// one, ascending and descending; and, for a complex type, between complex
/// ends.
std::vector<sequence_family> make_linspace_families(bool with_complex_ends)
{
	std::vector<sequence_family> result = {
		make_linspace_family(
			"from -1 to 1",
			scalar_value(-1.0),
			scalar_value(1.0),
			true,
			false
		),
		make_linspace_family(
			"from 0.1 up to 100",
			scalar_value(0.1F),
			scalar_value(std::int32_t(100)),
			false,
			false
		),
		make_linspace_family(
			"from 5 to -2.6",
			scalar_value(std::uint8_t(5)),
			scalar_value(-2.6),
			true,
			false
		),
	};
	if (with_complex_ends)
	{
		result.push_back(
			make_linspace_family(
				"from 1 - 2i to -3.5 + 0.3i",
				scalar_value(std::complex<double>(1.0, -2.0)),
				scalar_value(std::complex<float>(-3.5F, 0.3F)),
				true,
				true
			)
		);
		result.push_back(
			make_linspace_family(
				"from 0.1 + 0.7i up to -0.3 + 0.9i",
				scalar_value(std::complex<double>(0.1, 0.7)),
				scalar_value(std::complex<double>(-0.3, 0.9)),
				false,
				true
			)
		);
	}

	return result;
}

/// Whether a type has two parts.
bool is_complex_type(numerical_type type) noexcept
{
	return get_size(type) > get_size(make_real(type));
}

/// How closely the samples of a family of a count agree in a type: within
/// 2 epsilons of the magnitude, or within 4 where the spacing is a complex
/// quotient. An integer agrees exactly under either.
cuda::tolerance make_tolerance(
	const sequence_family &family,
	std::size_t count
)
{
	return cuda::tolerance::make_within_magnitude(
		family.is_complex ? 4 : 2,
		family.get_magnitude(count)
	);
}

/// Make the case of a sequence of a family, of a count, in a type.
differential_case make_case(
	const sequence_family &family,
	std::size_t count,
	numerical_type type
)
{
	return differential_case(
		family.make_operation(count),
		{ operand_specification({ count }, type) },
		{},
		{},
		{ make_tolerance(family, count) }
	);
}

/// Whether the operation of a family takes an output of a type.
bool admits(const sequence_family &family, numerical_type type)
{
	try
	{
		make_case(family, 1, type);
	}
	catch (const std::invalid_argument&)
	{
		return false;
	}

	return true;
}

/// Compare the sequences of the families a type has, of the swept counts
/// across the layouts and of the long one in both memories, contiguous and
/// strided. Returns the number of types the operation takes.
template <typename Families>
std::size_t check_sequences(
	const differential_run &runner,
	Families make_families
)
{
	std::uint64_t seed = 1;
	std::size_t admitted = 0;
	for (std::size_t index = 0; index < type_count; ++index)
	{
		const auto type = static_cast<numerical_type>(index);
		const std::vector<sequence_family> families = make_families(type);
		if (!admits(families.front(), type))
		{
			continue;
		}

		++admitted;
		INFO( to_string(type) );
		std::size_t compared = 0;
		for (const auto &family : families)
		{
			INFO( family.name );
			for (const auto count : swept_counts)
			{
				const auto test = make_case(family, count, type);
				const auto assignments =
					cuda::make_layout_sweep(test, make_span(device_memories));

				compared += cuda::check_agreement(
					runner,
					test,
					make_span(assignments),
					seed
				);
				seed += assignments.size();
			}

			const auto long_test = make_case(family, long_count, type);
			std::vector<placement_assignment> long_assignments;
			for (const auto memory : device_memories)
			{
				for (const auto layout : {
					placement_layout::contiguous,
					placement_layout::strided,
				})
				{
					long_assignments.push_back(
						cuda::make_uniform_assignment(
							long_test,
							operand_placement(layout, memory)
						)
					);
				}
			}
			compared += cuda::check_agreement(
				runner,
				long_test,
				make_span(long_assignments),
				seed
			);
			seed += long_assignments.size();
		}

		CHECK( compared > 0 );
	}

	return admitted;
}

} // anonymous namespace

TEST_CASE(
	"arange should make the sequences the CPU makes, in every type it takes "
	"and wherever the output lies",
	"[cuda][creation]"
)
{
	const cuda::cuda_fixture fixture;
	if (!fixture.has_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const differential_run runner(
		fixture.get_cpu_context(),
		fixture.get_context()
	);
	const auto admitted = check_sequences(
		runner,
		[] (numerical_type type)
		{
			// A negative value with a fraction has no unsigned counterpart.
			const bool is_floating =
				type == numerical_type::float16 ||
				type == numerical_type::float32 ||
				type == numerical_type::float64;
			return make_arange_families(is_floating);
		}
	);

	CHECK( admitted == 11 );
}

TEST_CASE(
	"linspace should make the sequences the CPU makes, in every type it "
	"takes and wherever the output lies",
	"[cuda][creation]"
)
{
	const cuda::cuda_fixture fixture;
	if (!fixture.has_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const differential_run runner(
		fixture.get_cpu_context(),
		fixture.get_context()
	);
	const auto admitted = check_sequences(
		runner,
		[] (numerical_type type)
		{
			return make_linspace_families(is_complex_type(type));
		}
	);

	CHECK( admitted == 6 );
}
