// SPDX-License-Identifier: GPL-3.0-only

#pragma once

namespace rexlib
{
namespace cuda
{

/**
 * @brief Throw if a call into cuFFT failed.
 *
 * @param result What the call returned, a `cufftResult`.
 * @param call The text of the call.
 * @param file The file the call was made in.
 * @param line The line the call was made at.
 *
 * @throws std::bad_alloc If cuFFT could not allocate what it needed.
 * @throws error Otherwise, if @p result is not success.
 */
void check_cufft(int result, const char* call, const char* file, int line);

/**
 * @brief Write to the standard error stream if a call into cuFFT failed.
 *
 * For destructors and other code that can not throw.
 *
 * @param result What the call returned, a `cufftResult`.
 * @param call The text of the call.
 * @param file The file the call was made in.
 * @param line The line the call was made at.
 */
void check_cufft_no_throw(
	int result,
	const char* call,
	const char* file,
	int line
) noexcept;

#define REXLIB_CUFFT_CHECK(val) \
	::rexlib::cuda::check_cufft( \
		static_cast<int>(val), #val, __FILE__, __LINE__ \
	)

#define REXLIB_CUFFT_CHECK_NO_THROW(val) \
	::rexlib::cuda::check_cufft_no_throw( \
		static_cast<int>(val), #val, __FILE__, __LINE__ \
	)

} // namespace cuda
} // namespace rexlib
