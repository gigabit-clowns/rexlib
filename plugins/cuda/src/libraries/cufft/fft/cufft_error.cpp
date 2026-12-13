// SPDX-License-Identifier: GPL-3.0-only

#include "cufft_error.hpp"

#include "../../../hardware/error.hpp"

#include <cstdio>
#include <new>
#include <sstream>
#include <string>

#include <cufft.h>

namespace rexlib
{
namespace cuda
{

namespace
{

/// cuFFT describes none of its results, so they are named here: those that
/// both CUDA 12 and 13 define and neither deprecates. The rest are left to
/// their number.
const char* describe(int result) noexcept
{
	switch (result)
	{
	case CUFFT_INVALID_PLAN: return "CUFFT_INVALID_PLAN";
	case CUFFT_ALLOC_FAILED: return "CUFFT_ALLOC_FAILED";
	case CUFFT_INVALID_TYPE: return "CUFFT_INVALID_TYPE";
	case CUFFT_INVALID_VALUE: return "CUFFT_INVALID_VALUE";
	case CUFFT_INTERNAL_ERROR: return "CUFFT_INTERNAL_ERROR";
	case CUFFT_EXEC_FAILED: return "CUFFT_EXEC_FAILED";
	case CUFFT_SETUP_FAILED: return "CUFFT_SETUP_FAILED";
	case CUFFT_INVALID_SIZE: return "CUFFT_INVALID_SIZE";
	case CUFFT_UNALIGNED_DATA: return "CUFFT_UNALIGNED_DATA";
	case CUFFT_INVALID_DEVICE: return "CUFFT_INVALID_DEVICE";
	case CUFFT_NO_WORKSPACE: return "CUFFT_NO_WORKSPACE";
	case CUFFT_NOT_IMPLEMENTED: return "CUFFT_NOT_IMPLEMENTED";
	case CUFFT_NOT_SUPPORTED: return "CUFFT_NOT_SUPPORTED";
	default: return "Unknown cuFFT result";
	}
}

std::string format_error(
	int result,
	const char* call,
	const char* file,
	int line
)
{
	std::ostringstream oss;
	oss << "cuFFT Error at: " << file << ":" << line << std::endl;
	oss << describe(result) << " (" << result << ") " << call << std::endl;
	return oss.str();
}

} // anonymous namespace

void check_cufft(int result, const char* call, const char* file, int line)
{
	if (result == CUFFT_SUCCESS)
	{
		return;
	}
	if (result == CUFFT_ALLOC_FAILED)
	{
		throw std::bad_alloc();
	}
	throw error(format_error(result, call, file, line));
}

void check_cufft_no_throw(
	int result,
	const char* call,
	const char* file,
	int line
) noexcept
{
	if (result == CUFFT_SUCCESS)
	{
		return;
	}

	// Reporting through the standard streams would allocate, and this runs
	// where there is no way left to handle a failure to do so.
	std::fprintf(
		stderr,
		"cuFFT Error at: %s:%d\n%s (%d) %s\n",
		file, line, describe(result), result, call
	);
}

} // namespace cuda
} // namespace rexlib
