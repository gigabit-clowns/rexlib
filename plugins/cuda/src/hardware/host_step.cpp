// SPDX-License-Identifier: GPL-3.0-only

#include "host_step.hpp"

#include "error.hpp"

#include <stdexcept>

#if defined(__SANITIZE_THREAD__)
#define REXLIB_CUDA_THREAD_SANITIZER
#elif defined(__has_feature)
#if __has_feature(thread_sanitizer)
#define REXLIB_CUDA_THREAD_SANITIZER
#endif
#endif

#ifdef REXLIB_CUDA_THREAD_SANITIZER
#include <sanitizer/tsan_interface.h>
#endif

namespace rexlib
{
namespace cuda
{

namespace
{

#ifdef REXLIB_CUDA_THREAD_SANITIZER
void* get_finished_host_steps_clock() noexcept
{
	// Only its address is used: the thread sanitizer keys a clock by it.
	static char clock;
	return &clock;
}
#endif

void announce_finished_host_step() noexcept
{
#ifdef REXLIB_CUDA_THREAD_SANITIZER
	__tsan_release(get_finished_host_steps_clock());
#endif
}

void CUDART_CB run_host_work(void *data)
{
	std::unique_ptr<host_work> work(static_cast<host_work*>(data));
	work->run();
	work.reset();
	announce_finished_host_step();
}

} // anonymous namespace

host_work::~host_work() = default;

void enqueue_host_step(cudaStream_t stream, std::unique_ptr<host_work> work)
{
	if (!work)
	{
		throw std::invalid_argument(
			"enqueue_host_step: The work can not be nullptr."
		);
	}

	REXLIB_CUDA_CHECK( cudaLaunchHostFunc(stream, run_host_work, work.get()) );

	// The callback owns it from here on.
	[[maybe_unused]] const host_work *const owned_by_callback = work.release();
}

void observe_finished_host_steps() noexcept
{
#ifdef REXLIB_CUDA_THREAD_SANITIZER
	__tsan_acquire(get_finished_host_steps_clock());
#endif
}

} // namespace cuda
} // namespace rexlib
