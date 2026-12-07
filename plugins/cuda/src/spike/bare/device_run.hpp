// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// A0 spike. Host helpers of the bare experiments: device memory, a launch
// geometry and a bit comparison. Not a proposal for the plugin.

#include <cuda_runtime.h>

#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#define SPIKE_CHECK(call) \
	do \
	{ \
		const cudaError_t spike_status = (call); \
		if (spike_status != cudaSuccess) \
		{ \
			std::fprintf( \
				stderr, "%s:%d: %s: %s\n", __FILE__, __LINE__, #call, \
				cudaGetErrorString(spike_status) \
			); \
			std::exit(2); \
		} \
	} while (false)

namespace spike
{

template <typename T>
class device_array
{
public:
	explicit device_array(std::size_t count)
		: m_count(count)
	{
		SPIKE_CHECK(cudaMalloc(&m_data, count * sizeof(T)));
	}

	explicit device_array(const std::vector<T> &values)
		: device_array(values.size())
	{
		SPIKE_CHECK(cudaMemcpy(
			m_data, values.data(), m_count * sizeof(T),
			cudaMemcpyHostToDevice
		));
	}

	device_array(const device_array &other) = delete;
	device_array& operator=(const device_array &other) = delete;

	~device_array()
	{
		cudaFree(m_data);
	}

	T* get() const noexcept
	{
		return static_cast<T*>(m_data);
	}

	std::vector<T> download() const
	{
		std::vector<T> result(m_count);
		SPIKE_CHECK(cudaMemcpy(
			result.data(), m_data, m_count * sizeof(T),
			cudaMemcpyDeviceToHost
		));
		return result;
	}

private:
	void *m_data = nullptr;
	std::size_t m_count;
};

inline unsigned block_count(std::size_t count, unsigned block_size = 256)
{
	return static_cast<unsigned>((count + block_size - 1) / block_size);
}

inline bool is_not_a_number(float value) { return value != value; }
inline bool is_not_a_number(double value) { return value != value; }
template <typename T>
bool is_not_a_number(const T&) { return false; }

struct differences
{
	// Elements whose bits differ and that are not both not-a-number.
	std::size_t values = 0;
	// Elements that are not-a-number on both sides with different bits.
	std::size_t nan_bits = 0;
};

template <typename T>
differences count_bit_differences(
	const std::vector<T> &left,
	const std::vector<T> &right
)
{
	differences result;
	for (std::size_t i = 0; i < left.size(); ++i)
	{
		if (std::memcmp(&left[i], &right[i], sizeof(T)) != 0)
		{
			if (is_not_a_number(left[i]) && is_not_a_number(right[i]))
			{
				++result.nan_bits;
			}
			else
			{
				++result.values;
			}
		}
	}
	return result;
}

inline int report(const char *name, differences found, std::size_t count)
{
	std::printf(
		"%-44s %s (%zu of %zu differ; %zu more only in the bits of a NaN)\n",
		name, found.values == 0 ? "equal" : "DIFFERENT", found.values,
		count, found.nan_bits
	);
	return found.values == 0 ? 0 : 1;
}

} // namespace spike
