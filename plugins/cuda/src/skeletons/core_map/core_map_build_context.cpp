// SPDX-License-Identifier: GPL-3.0-only

#include "core_map_build_context.hpp"

#include "../../hardware/cuda_command_queue.hpp"
#include "../../hardware/device_table.hpp"

#include <rexlib/core/platform/assert.hpp>

#include <utility>

namespace rexlib
{
namespace cuda
{

core_map_build_context::core_map_build_context(
	const core_map_plan &plan,
	command_queue &queue,
	program_cache *cache
) noexcept
	: m_plan(&plan)
	, m_queue(&queue)
	, m_cache(cache)
	, m_tables()
{
}

const core_map_plan& core_map_build_context::get_plan() const noexcept
{
	return *m_plan;
}

int core_map_build_context::get_ordinal() const
{
	return cuda_command_queue::cast(*m_queue).get_ordinal();
}

program_cache* core_map_build_context::get_cache() const noexcept
{
	return m_cache;
}

const void* core_map_build_context::hold(
	std::shared_ptr<const device_table> table
)
{
	REXLIB_ASSERT(table != nullptr);
	const auto *result = table->get_data();
	m_tables.push_back(std::move(table));
	return result;
}

std::vector<std::shared_ptr<const device_table>>
core_map_build_context::take_tables() noexcept
{
	return std::exchange(m_tables, {});
}

} // namespace cuda
} // namespace rexlib
