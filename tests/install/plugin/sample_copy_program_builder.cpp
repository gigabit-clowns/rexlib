// SPDX-License-Identifier: GPL-3.0-only

#include "sample_copy_program_builder.hpp"

#include "sample_copy_program.hpp"
#include "sample_packed_input.hpp"
#include "sample_program_builder_registry.hpp"

#include <rexlib/core/dispatch/program_builder_registration.hpp>
#include <rexlib/core/dispatch/program_cache.hpp>
#include <rexlib/core/dispatch/program_cache_key.hpp>

#include <cstddef>
#include <utility>
#include <vector>

namespace sample
{

namespace
{

const rexlib::program_builder_registration<sample_copy_program_builder>
	registration(get_sample_program_builder_registry());

/**
 * @brief Key of the packed input in a program cache.
 *
 * The sample backend has one device, so a cache holds one packed input. A
 * backend with several puts the device in the key.
 */
class sample_packed_input_key final
	: public rexlib::program_cache_key
{
public:
	std::size_t hash() const noexcept override
	{
		return 0;
	}

	bool equals(
		const rexlib::program_cache_key & /*other*/
	) const noexcept override
	{
		return true;
	}
};

std::shared_ptr<sample_packed_input> find_packed_input(
	rexlib::program_cache *cache
)
{
	if (cache == nullptr)
	{
		return std::make_shared<sample_packed_input>();
	}

	auto result = std::static_pointer_cast<sample_packed_input>(
		cache->touch(sample_packed_input_key())
	);
	if (!result)
	{
		result = std::make_shared<sample_packed_input>();
		cache->store(std::make_unique<sample_packed_input_key>(), result);
	}
	return result;
}

std::vector<std::size_t> get_extents(
	const rexlib::operand_descriptor &descriptor
)
{
	std::vector<std::size_t> result;
	descriptor.get_layout().get_extents(result);
	return result;
}

} // anonymous namespace

rexlib::backend_priority sample_copy_program_builder::get_suitability(
	const rexlib::operation &operation,
	rexlib::span<const rexlib::operand_descriptor> output_descriptors,
	rexlib::span<const rexlib::operand_descriptor> input_descriptors,
	rexlib::command_queue &queue
) const
{
	const auto result = rule_program_builder::get_suitability(
		operation,
		output_descriptors,
		input_descriptors,
		queue
	);
	if (result == rexlib::backend_priority::unsupported)
	{
		return result;
	}

	const auto destination_extents = get_extents(output_descriptors[0]);
	const auto source_extents = get_extents(input_descriptors[0]);
	if (
		destination_extents.size() != 1 ||
		source_extents != destination_extents
	)
	{
		return rexlib::backend_priority::unsupported;
	}

	return result;
}

sample_copy_plan sample_copy_program_builder::make_plan(
	const rexlib::ops::copy_operation & /*operation*/,
	rexlib::span<const rexlib::operand_descriptor> output_descriptors,
	rexlib::span<const rexlib::operand_descriptor> input_descriptors
) const
{
	return sample_copy_plan{
		output_descriptors[0].get_layout(),
		input_descriptors[0]
	};
}

std::shared_ptr<rexlib::program>
sample_copy_program_builder::make_copy_program(
	sample_copy_plan &plan,
	rexlib::program_cache *cache
)
{
	std::vector<std::size_t> extents;
	plan.destination.get_extents(extents);
	std::vector<std::ptrdiff_t> strides;
	plan.destination.get_strides(strides);

	return std::make_shared<sample_copy_program>(
		find_packed_input(cache),
		std::move(plan.source),
		extents.at(0),
		plan.destination.get_offset(),
		strides.at(0)
	);
}

} // namespace sample
