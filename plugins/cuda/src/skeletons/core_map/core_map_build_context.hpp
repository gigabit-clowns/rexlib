// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <memory>
#include <vector>

namespace rexlib
{

class command_queue;
class program_cache;

namespace cuda
{

class core_map_plan;
class device_table;

/**
 * @brief What the arguments of a core map program are derived from besides
 * its operation, when the program is built: the plan, the device and the
 * program cache, and the device tables the program reads.
 *
 * A table the arguments hand a kernel is held here, and then by the
 * program, which records each launch that reads it.
 */
class core_map_build_context
{
public:
	/**
	 * @brief Construct the context of a build.
	 *
	 * @param plan The plan of the program. Outlives the context.
	 * @param queue The queue the program is built for. Outlives the
	 * context.
	 * @param cache The program cache, or null.
	 */
	core_map_build_context(
		const core_map_plan &plan,
		command_queue &queue,
		program_cache *cache
	) noexcept;

	/**
	 * @brief Get the plan of the program, with the cores of its operands.
	 *
	 * @return const core_map_plan& The plan.
	 */
	const core_map_plan& get_plan() const noexcept;

	/**
	 * @brief Get the device the program is built for.
	 *
	 * @return int Its ordinal.
	 * @throws std::invalid_argument If the queue is not a CUDA queue.
	 */
	int get_ordinal() const;

	/**
	 * @brief Get the program cache.
	 *
	 * @return program_cache* The cache, or null.
	 */
	program_cache* get_cache() const noexcept;

	/**
	 * @brief Hold a table that the kernels of the program read.
	 *
	 * @param table The table, on the device of the program. Not null.
	 * @return const void* Its values on the device.
	 */
	const void* hold(std::shared_ptr<const device_table> table);

	/**
	 * @brief Take the tables held so far.
	 *
	 * @return std::vector<std::shared_ptr<const device_table>> The tables,
	 * in the order they were held. None are left.
	 */
	std::vector<std::shared_ptr<const device_table>> take_tables() noexcept;

private:
	const core_map_plan *m_plan;
	command_queue *m_queue;
	program_cache *m_cache;
	std::vector<std::shared_ptr<const device_table>> m_tables;
};

} // namespace cuda
} // namespace rexlib
