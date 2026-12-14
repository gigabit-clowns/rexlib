// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/hardware/content_stamp.hpp>

#include <atomic>
#include <cstdint>

namespace rexlib
{

/**
 * @brief Gives the stamps of one piece of memory.
 *
 * Holds the stamp of what the memory contains now. Whoever writes the memory
 * renews it, so that a stamp taken before the write matches none taken after
 * it. A stamp is never given twice, by this source or by another.
 *
 * The contents are known only while the library can see every write, which
 * holds for memory it allocated and has handed to nobody. Once the memory is
 * handed out for writing its stamp is revoked for good: nothing says when
 * such a pointer stops being used.
 *
 * All the members can be called from several threads at once.
 */
class content_stamp_source
{
public:
	/**
	 * @brief Construct the source of a piece of memory.
	 *
	 * @param known Whether the library is the only one able to write the
	 * memory. If false, the contents are never known.
	 */
	explicit content_stamp_source(bool known) noexcept;
	content_stamp_source(const content_stamp_source &other) = delete;
	content_stamp_source(content_stamp_source &&other) = delete;
	~content_stamp_source() = default;

	content_stamp_source&
	operator=(const content_stamp_source &other) = delete;
	content_stamp_source&
	operator=(content_stamp_source &&other) = delete;

	/**
	 * @brief Get the stamp of what the memory contains now.
	 *
	 * @return content_stamp The stamp. It stands for no known contents if
	 * they were never known or the stamp was revoked.
	 */
	content_stamp get() const noexcept;

	/**
	 * @brief Record that the memory is written.
	 *
	 * The stamps given so far match none given from now on. Contents that
	 * are not known stay so.
	 */
	void renew() noexcept;

	/**
	 * @brief Record that the memory can be written without notice.
	 *
	 * The contents are not known from now on, whatever is renewed.
	 */
	void revoke() noexcept;

private:
	std::atomic<std::uint64_t> m_value;

};

} // namespace rexlib
