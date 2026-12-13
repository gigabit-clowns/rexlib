// SPDX-License-Identifier: GPL-3.0-only

#include "cufft_plan.hpp"

#include "cufft_error.hpp"

#include "../../../hardware/device_guard.hpp"
#include "../../../hardware/error.hpp"
#include "../../../hardware/event.hpp"
#include "../../../logger.hpp"

#include <rexlib/core/platform/assert.hpp>

#include <array>
#include <exception>
#include <stdexcept>
#include <type_traits>
#include <utility>

#include <cufft.h>

namespace rexlib
{
namespace cuda
{

static_assert(
	std::is_same<cufftHandle, int>::value,
	"A cuFFT handle is held as an int."
);

namespace
{

bool is_double_precision(numerical_type complex_type)
{
	switch (complex_type)
	{
	case numerical_type::complex_float32: return false;
	case numerical_type::complex_float64: return true;
	default:
		throw std::invalid_argument(
			"cufft_plan: Only complex_float32 and complex_float64 are transformed."
		);
	}
}

/// The cuFFT type of a kind of transform, in single or double precision.
cufftType get_type(fourier_transform_kind kind, bool double_precision)
{
	switch (kind)
	{
	case fourier_transform_kind::real_to_complex:
		return double_precision ? CUFFT_D2Z : CUFFT_R2C;
	case fourier_transform_kind::complex_to_real:
		return double_precision ? CUFFT_Z2D : CUFFT_C2R;
	case fourier_transform_kind::complex_to_complex:
	default:
		return double_precision ? CUFFT_Z2Z : CUFFT_C2C;
	}
}

/// The extents and embeds of a geometry, as cuFFT reads them.
std::array<long long, 3> to_cufft(const std::array<std::int64_t, 3> &values)
{
	return {{ values[0], values[1], values[2] }};
}

} // anonymous namespace

cufft_plan::cufft_plan(
	const fourier_transform_geometry &geometry,
	numerical_type complex_type,
	int ordinal
)
	: m_handle(0)
	, m_ordinal(ordinal)
	, m_kind(geometry.get_kind())
	, m_double_precision(is_double_precision(complex_type))
	, m_work_size(0)
{
	const device_guard guard(ordinal);
	REXLIB_CUFFT_CHECK( cufftCreate(&m_handle) );
	try
	{
		REXLIB_CUFFT_CHECK( cufftSetAutoAllocation(m_handle, 0) );

		auto extents = to_cufft(geometry.get_extents());
		auto input_embed = to_cufft(geometry.get_input().get_embed());
		auto output_embed = to_cufft(geometry.get_output().get_embed());
		REXLIB_CUFFT_CHECK(
			cufftMakePlanMany64(
				m_handle,
				static_cast<int>(geometry.get_rank()),
				extents.data(),
				input_embed.data(),
				geometry.get_input().get_stride(),
				geometry.get_input().get_distance(),
				output_embed.data(),
				geometry.get_output().get_stride(),
				geometry.get_output().get_distance(),
				get_type(m_kind, m_double_precision),
				geometry.get_batch(),
				&m_work_size
			)
		);
	}
	catch (...)
	{
		REXLIB_CUFFT_CHECK_NO_THROW( cufftDestroy(m_handle) );
		throw;
	}
}

cufft_plan::~cufft_plan()
{
	try
	{
		for (const auto &pending : m_pending)
		{
			pending->wait();
		}
	}
	catch (const std::exception &exception)
	{
		REXLIB_CUDA_LOG_ERROR(
			"Waiting for the transforms of a cuFFT plan failed in "
			"~cufft_plan(): {}",
			exception.what()
		);
	}

	const device_guard guard(m_ordinal);
	REXLIB_CUFFT_CHECK_NO_THROW( cufftDestroy(m_handle) );
}

std::size_t cufft_plan::get_work_size() const noexcept
{
	return m_work_size;
}

void cufft_plan::execute(
	ops::fourier_direction direction,
	void *output,
	const void *input,
	void *work_area,
	cudaStream_t stream
) const
{
	REXLIB_ASSERT(
		m_kind == fourier_transform_kind::complex_to_complex ||
		(m_kind == fourier_transform_kind::real_to_complex) ==
			(direction == ops::fourier_direction::forward)
	);
	const auto sign = direction == ops::fourier_direction::forward
		? CUFFT_FORWARD
		: CUFFT_INVERSE;
	// cuFFT takes the input as writable. An out-of-place transform from a
	// complex or real input leaves it as it was; one to a real output is
	// given memory it may overwrite.
	auto *source = const_cast<void*>(input);

	const std::lock_guard<std::mutex> lock(m_mutex);

	// The events of transforms that are done are taken back first, so that
	// as many are kept as transforms may still run.
	for (auto it = m_pending.begin(); it != m_pending.end();)
	{
		if ((*it)->is_signaled())
		{
			m_idle.push_back(std::move(*it));
			it = m_pending.erase(it);
		}
		else
		{
			++it;
		}
	}
	if (m_idle.empty())
	{
		m_idle.push_back(std::make_unique<event>(m_ordinal));
	}

	REXLIB_CUFFT_CHECK( cufftSetStream(m_handle, stream) );
	REXLIB_CUFFT_CHECK( cufftSetWorkArea(m_handle, work_area) );
	switch (m_kind)
	{
	case fourier_transform_kind::real_to_complex:
		if (m_double_precision)
		{
			REXLIB_CUFFT_CHECK(
				cufftExecD2Z(
					m_handle,
					static_cast<cufftDoubleReal*>(source),
					static_cast<cufftDoubleComplex*>(output)
				)
			);
		}
		else
		{
			REXLIB_CUFFT_CHECK(
				cufftExecR2C(
					m_handle,
					static_cast<cufftReal*>(source),
					static_cast<cufftComplex*>(output)
				)
			);
		}
		break;
	case fourier_transform_kind::complex_to_real:
		if (m_double_precision)
		{
			REXLIB_CUFFT_CHECK(
				cufftExecZ2D(
					m_handle,
					static_cast<cufftDoubleComplex*>(source),
					static_cast<cufftDoubleReal*>(output)
				)
			);
		}
		else
		{
			REXLIB_CUFFT_CHECK(
				cufftExecC2R(
					m_handle,
					static_cast<cufftComplex*>(source),
					static_cast<cufftReal*>(output)
				)
			);
		}
		break;
	case fourier_transform_kind::complex_to_complex:
	default:
		if (m_double_precision)
		{
			REXLIB_CUFFT_CHECK(
				cufftExecZ2Z(
					m_handle,
					static_cast<cufftDoubleComplex*>(source),
					static_cast<cufftDoubleComplex*>(output),
					sign
				)
			);
		}
		else
		{
			REXLIB_CUFFT_CHECK(
				cufftExecC2C(
					m_handle,
					static_cast<cufftComplex*>(source),
					static_cast<cufftComplex*>(output),
					sign
				)
			);
		}
		break;
	}

	auto &recorded = m_idle.back();
	REXLIB_CUDA_CHECK( cudaEventRecord(recorded->get_handle(), stream) );
	m_pending.push_back(std::move(recorded));
	m_idle.pop_back();
}

} // namespace cuda
} // namespace rexlib
