// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/em/skeletons/central_slice/prepared_slice_volume_set.hpp>
#include <backends/cpu/loops/loop_schedule.hpp>

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/dispatch/program_cache_key.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>

#include <complex>
#include <cstddef>
#include <memory>
#include <mutex>

namespace rexlib
{

class program_cache;

namespace cpu
{

/**
 * @brief What a launch wants prepared: the volume operand and the guard
 * planes its window needs.
 */
struct prepared_slice_volumes_source
{
	/// The volume operand, with the stamp of the launch. Its trailing axes
	/// are the core (N, N, N / 2 + 1) of each volume, its leading ones
	/// index the volumes.
	operand_descriptor volume;
	/// The number of guard planes.
	std::size_t guard;
};

/**
 * @brief The prepared volumes the CPU keeps, which programs share.
 *
 * A read returns the forms of the volumes of a source, which it fills
 * unless they hold what the fill would write: the source they were filled
 * from, whose operand still holds what it held
 * (operand_descriptor::has_contents_of), with as many guard planes or
 * more. A fill replaces the forms; a read returned before it keeps the
 * forms it was given.
 *
 * Reads are safe from any number of threads. A fill holds the others back.
 *
 * @tparam T The real type of the volumes.
 */
template <typename T>
class prepared_slice_volumes
{
public:
	using complex_type = std::complex<T>;

	prepared_slice_volumes() = default;
	prepared_slice_volumes(const prepared_slice_volumes &other) = delete;
	prepared_slice_volumes(prepared_slice_volumes &&other) = delete;
	~prepared_slice_volumes() = default;

	prepared_slice_volumes&
	operator=(const prepared_slice_volumes &other) = delete;
	prepared_slice_volumes&
	operator=(prepared_slice_volumes &&other) = delete;

	/**
	 * @brief Get the forms of the volumes of a source, filled if need be.
	 *
	 * A fill that throws leaves no source held, and the next read fills
	 * again.
	 *
	 * @param source The volumes.
	 * @param operand The volume operand, at its element 0.
	 * @param schedule The threads a fill may spread over.
	 * @return std::shared_ptr<const prepared_slice_volume_set<T>> The forms.
	 *
	 * @throws std::bad_alloc If there is no memory for the forms.
	 */
	std::shared_ptr<const prepared_slice_volume_set<T>> read(
		const prepared_slice_volumes_source &source,
		const complex_type *operand,
		const loop_schedule &schedule
	);

	/**
	 * @brief Get the number of fills so far.
	 *
	 * @return std::size_t The number of reads that filled the forms.
	 */
	std::size_t get_fill_count() const;

private:
	mutable std::mutex m_mutex;
	std::shared_ptr<const prepared_slice_volume_set<T>> m_volumes;
	std::unique_ptr<prepared_slice_volumes_source> m_source;
	std::size_t m_fill_count = 0;

	bool holds(const prepared_slice_volumes_source &source) const noexcept;
};

/**
 * @brief Get the number of fills issued so far by every
 * prepared_slice_volumes of the process.
 *
 * A test that launches through a dispatcher, whose program cache holds
 * the prepared volumes, counts the fills with it.
 *
 * @return std::size_t The number of fills.
 */
std::size_t get_total_slice_volume_fill_count() noexcept;

/**
 * @brief Count a fill of a prepared_slice_volumes.
 */
void count_slice_volume_fill() noexcept;

/**
 * @brief The key of the prepared volumes of a real type in a program
 * cache.
 */
class prepared_slice_volumes_key final
	: public program_cache_key
{
public:
	/**
	 * @brief Construct the key of a real type.
	 *
	 * @param type float32 or float64.
	 */
	explicit prepared_slice_volumes_key(numerical_type type) noexcept;

	std::size_t hash() const noexcept override;
	bool equals(const program_cache_key &other) const noexcept override;

private:
	numerical_type m_type;
};

/**
 * @brief Get the prepared volumes of a real type: the cache's, or new ones
 * the caller keeps alone.
 *
 * @tparam T The real type.
 * @param cache The cache, or null.
 * @return std::shared_ptr<prepared_slice_volumes<T>> The prepared volumes.
 */
template <typename T>
std::shared_ptr<prepared_slice_volumes<T>> find_prepared_slice_volumes(
	program_cache *cache
);

} // namespace cpu
} // namespace rexlib

#include "prepared_slice_volumes.inl"
