// SPDX-License-Identifier: GPL-3.0-only

#include "ctf_transfer_table.hpp"

#include <backends/cpu/loops/parallel_grain.hpp>

#include <rexlib/core/layout/joint_cursor.hpp>

namespace rexlib
{
namespace cpu
{

template <typename T>
inline
ctf_transfer_table<T>::ctf_transfer_table(
	const ctf_transfer_evaluator<T> &evaluator,
	const joint_layout &elements,
	const T *ctf,
	std::size_t byte_budget,
	const loop_schedule &schedule
)
	: m_evaluator(evaluator)
	, m_holds_images(false)
{
	const auto image_size = m_evaluator.get_image_size();
	const auto count = elements.compute_element_count();
	m_holds_images = count <= byte_budget / (image_size * sizeof(T));
	if (!m_holds_images)
	{
		return;
	}

	m_images.resize(count * image_size);
	schedule.with_grain(grain_for_cost(image_size)).run(
		count,
		[&] (std::size_t begin, std::size_t end)
		{
			joint_cursor cursor;
			for (auto index = begin; index < end; ++index)
			{
				elements.seek(cursor, index);
				m_evaluator.evaluate(
					ctf + cursor.get_offsets()[0],
					m_images.data() + index * image_size
				);
			}
		}
	);
}

template <typename T>
inline
const ctf_transfer_evaluator<T>&
ctf_transfer_table<T>::get_evaluator() const noexcept
{
	return m_evaluator;
}

template <typename T>
inline
bool ctf_transfer_table<T>::holds_images() const noexcept
{
	return m_holds_images;
}

template <typename T>
inline
const T* ctf_transfer_table<T>::get_image(std::size_t index) const noexcept
{
	return m_images.data() + index * m_evaluator.get_image_size();
}

} // namespace cpu
} // namespace rexlib
