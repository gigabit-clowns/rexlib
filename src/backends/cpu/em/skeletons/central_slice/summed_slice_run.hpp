// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "slice_entry.hpp"
#include "summed_slice.hpp"
#include "summed_slice_weight.hpp"

#include <rexlib/core/span.hpp>

#include <complex>
#include <cstddef>
#include <vector>

namespace rexlib
{
namespace cpu
{

/**
 * @brief The summed slices of a run, with what their insertion reads.
 *
 * A run holds a number of summed slices. Each has its entry, its state
 * under the sample weights of a summed slice and its phase factors:
 * n / 2 + 1 along x and then n along y.
 *
 * @tparam T The real type of the samples.
 */
template <typename T>
class summed_slice_run
{
public:
	using complex_type = std::complex<T>;
	using state_type = summed_slice_weight::slice_state<T>;

	/**
	 * @brief Construct a run of empty sums.
	 *
	 * @param extent The extent n of a slice.
	 * @param size The number of summed slices.
	 */
	summed_slice_run(std::size_t extent, std::size_t size);

	summed_slice_run(const summed_slice_run &other) = delete;
	summed_slice_run(summed_slice_run &&other) = delete;
	~summed_slice_run() = default;

	summed_slice_run& operator=(const summed_slice_run &other) = delete;
	summed_slice_run& operator=(summed_slice_run &&other) = delete;

	/**
	 * @brief Get the number of summed slices.
	 *
	 * @return std::size_t The number of summed slices.
	 */
	std::size_t get_size() const noexcept;

	/**
	 * @brief Get a summed slice.
	 *
	 * @param index The summed slice.
	 * @return summed_slice<T>& The summed slice.
	 */
	summed_slice<T>& get_sum(std::size_t index) noexcept;

	/**
	 * @brief Get a summed slice.
	 *
	 * @param index The summed slice.
	 * @return const summed_slice<T>& The summed slice.
	 */
	const summed_slice<T>& get_sum(std::size_t index) const noexcept;

	/**
	 * @brief Get the state of a summed slice under its sample weights.
	 *
	 * @param index The summed slice.
	 * @return const state_type& The state.
	 */
	const state_type& get_state(std::size_t index) const noexcept;

	/**
	 * @brief Get the phase factors of a summed slice.
	 *
	 * @param index The summed slice.
	 * @return complex_type* The n / 2 + 1 factors along x and then the n
	 * along y.
	 */
	complex_type* get_phases(std::size_t index) noexcept;

	/**
	 * @brief Get the phase factors of a summed slice.
	 *
	 * @param index The summed slice.
	 * @return const complex_type* The n / 2 + 1 factors along x and then
	 * the n along y.
	 */
	const complex_type* get_phases(std::size_t index) const noexcept;

	/**
	 * @brief Set the entry of a summed slice.
	 *
	 * @param index The summed slice.
	 * @param entry The entry.
	 */
	void set_entry(std::size_t index, const slice_entry &entry) noexcept;

	/**
	 * @brief Get the entry of a summed slice.
	 *
	 * @param index The summed slice.
	 * @return const slice_entry& The entry.
	 */
	const slice_entry& get_entry(std::size_t index) const noexcept;

	/**
	 * @brief Get the entries of the first summed slices.
	 *
	 * @param count The number of summed slices. At most the size of the
	 * run.
	 * @return span<const slice_entry> The entries.
	 */
	span<const slice_entry> get_entries(std::size_t count) const noexcept;

private:
	std::size_t m_table_size;
	std::vector<summed_slice<T>> m_sums;
	std::vector<state_type> m_states;
	std::vector<slice_entry> m_entries;
	std::vector<complex_type> m_phases;
};

} // namespace cpu
} // namespace rexlib

#include "summed_slice_run.inl"
