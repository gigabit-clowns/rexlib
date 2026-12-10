// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "conformance_dispatcher.hpp"
#include "conformance_environment.hpp"

#include <catch2/catch_test_macros.hpp>

#include <rexlib/functional/creation.hpp>
#include <rexlib/functional/reshaping.hpp>
#include <rexlib/functional/transfer.hpp>
#include <rexlib/functional/view.hpp>
#include <rexlib/core/dispatch/execution_context.hpp>
#include <rexlib/core/hardware/buffer.hpp>
#include <rexlib/core/hardware/device_context.hpp>
#include <rexlib/core/hardware/memory_resource.hpp>
#include <rexlib/core/hardware/memory_resource_affinity.hpp>
#include <rexlib/core/hardware/memory_resource_kind.hpp>
#include <rexlib/core/layout/dynamic_subscript.hpp>
#include <rexlib/core/layout/slice.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/ndarray/array_descriptor.hpp>
#include <rexlib/core/ndarray/array_ref.hpp>
#include <rexlib/core/ndarray/const_array_ref.hpp>
#include <rexlib/core/ndarray/host_access.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/numerical/numerical_type_traits.hpp>
#include <rexlib/core/span.hpp>

#include <cstddef>
#include <memory>
#include <ostream>
#include <sstream>
#include <vector>

namespace rexlib
{

// A contiguous array in host memory holding values, in the order of its
// indices with the last axis fastest.
template <typename T>
array make_host_array(
	const execution_context &context,
	const array_descriptor &descriptor,
	const std::vector<T> &values
)
{
	REQUIRE( get_size(descriptor.get_data_type()) == sizeof(T) );
	REQUIRE(
		descriptor.get_layout().compute_storage_requirement() ==
		values.size()
	);

	auto result =
		empty(descriptor, memory_resource_affinity::host, context);
	auto *data = static_cast<T*>(get_host_data(array_ref(result)));
	for (std::size_t i = 0; i < values.size(); ++i)
	{
		data[i] = values[i];
	}
	return result;
}

// The array of make_host_array, in the device memory of the context.
template <typename T>
array upload(
	const execution_context &context,
	const array_descriptor &descriptor,
	const std::vector<T> &values
)
{
	auto host = make_host_array(context, descriptor, values);
	return to_device(host, context);
}

namespace detail
{

template <typename T>
std::vector<T> read_host_values(const_array_ref array)
{
	const auto &layout = array.get_descriptor().get_layout();
	std::vector<std::size_t> extents;
	std::vector<std::ptrdiff_t> strides;
	layout.get_extents(extents);
	layout.get_strides(strides);

	std::size_t count = 1;
	for (const auto extent : extents)
	{
		count *= extent;
	}

	const auto *data = static_cast<const T*>(get_host_data(array));
	std::vector<T> result;
	result.reserve(count);
	std::vector<std::size_t> index(extents.size(), 0);
	for (std::size_t i = 0; i < count; ++i)
	{
		auto position = layout.get_offset();
		for (std::size_t axis = 0; axis < extents.size(); ++axis)
		{
			position += static_cast<std::ptrdiff_t>(index[axis]) *
				strides[axis];
		}
		result.push_back(data[position]);

		for (auto axis = extents.size(); axis > 0; --axis)
		{
			if (++index[axis - 1] < extents[axis - 1])
			{
				break;
			}
			index[axis - 1] = 0;
		}
	}
	return result;
}

} // namespace detail

// The values of an array, in the order of its indices with the last axis
// fastest, wherever it is and whatever its layout.
template <typename T>
std::vector<T> download(
	const execution_context &context,
	const_array_ref array
)
{
	REQUIRE( array.get_storage() != nullptr );
	const auto data_type = array.get_descriptor().get_data_type();
	REQUIRE( get_size(data_type) == sizeof(T) );

	const auto kind = array.get_storage()->get_memory_resource().get_kind();
	if (is_host_accessible(kind))
	{
		return detail::read_host_values<T>(array);
	}

	const auto copy = to_host_copy(array, context);
	return detail::read_host_values<T>(copy);
}

/**
 * @brief How an operand's elements lie in its storage.
 *
 * Every layout but the contiguous one leaves storage outside the operand,
 * which holds a guard value: an operation that reads it, or writes to it,
 * gives itself away.
 */
enum class operand_layout
{
	contiguous, ///< In the order of the indices, the last axis fastest.
	strided,    ///< Every other element of a larger array, on every axis.
	reversed,   ///< In the reverse order of the indices, on every axis.
	offset,     ///< Past the first element of a larger array, on every axis.
	transposed, ///< In the order of the indices, the first axis fastest.
	broadcast   ///< Repeating along the first axis, with a stride of 0.
};

inline std::ostream& operator<<(std::ostream &os, operand_layout layout)
{
	switch (layout)
	{
	case operand_layout::contiguous: return os << "contiguous";
	case operand_layout::strided: return os << "strided";
	case operand_layout::reversed: return os << "reversed";
	case operand_layout::offset: return os << "offset";
	case operand_layout::transposed: return os << "transposed";
	case operand_layout::broadcast: return os << "broadcast";
	}
	return os << "unknown";
}

namespace detail
{

inline std::size_t count_elements(const std::vector<std::size_t> &extents)
{
	std::size_t result = 1;
	for (const auto extent : extents)
	{
		result *= extent;
	}
	return result;
}

/**
 * @brief Where an operand of a layout lies in the storage it views.
 *
 * Holds the extents of that storage, contiguous, and the position in it of
 * each element of the operand, in the order of the operand's indices.
 */
class operand_placement
{
public:
	operand_placement(
		const std::vector<std::size_t> &extents,
		operand_layout layout
	)
		: m_storage_extents(extents)
	{
		const auto rank = extents.size();
		for (std::size_t axis = 0; axis < rank; ++axis)
		{
			if (layout == operand_layout::strided)
			{
				m_storage_extents[axis] = 2 * extents[axis];
			}
			else if (layout == operand_layout::offset)
			{
				m_storage_extents[axis] = extents[axis] + 1;
			}
			else if (layout == operand_layout::transposed)
			{
				m_storage_extents[axis] = extents[rank - 1 - axis];
			}
		}

		std::vector<std::size_t> strides(rank, 1);
		for (auto axis = rank; axis > 1; --axis)
		{
			strides[axis - 2] = strides[axis - 1] * m_storage_extents[axis - 1];
		}

		const auto count = count_elements(extents);
		std::vector<std::size_t> index(rank, 0);
		m_positions.reserve(count);
		for (std::size_t i = 0; i < count; ++i)
		{
			std::size_t position = 0;
			for (std::size_t axis = 0; axis < rank; ++axis)
			{
				position += place(layout, extents, index, axis) *
					(layout == operand_layout::transposed ?
						strides[rank - 1 - axis] :
						strides[axis]);
			}
			m_positions.push_back(position);

			for (auto axis = rank; axis > 0; --axis)
			{
				if (++index[axis - 1] < extents[axis - 1])
				{
					break;
				}
				index[axis - 1] = 0;
			}
		}
	}

	const std::vector<std::size_t>& get_storage_extents() const noexcept
	{
		return m_storage_extents;
	}

	const std::vector<std::size_t>& get_positions() const noexcept
	{
		return m_positions;
	}

	/**
	 * @brief The operand, as a view of the storage that holds it.
	 */
	static array view(
		array &storage,
		const std::vector<std::size_t> &extents,
		operand_layout layout
	)
	{
		const auto rank = extents.size();
		std::vector<dynamic_subscript> subscripts;
		for (std::size_t axis = 0; axis < rank; ++axis)
		{
			const auto extent = extents[axis];
			if (layout == operand_layout::strided)
			{
				subscripts.emplace_back(slice(0, extent, 2));
			}
			else if (layout == operand_layout::reversed)
			{
				subscripts.emplace_back(
					slice(static_cast<std::ptrdiff_t>(extent) - 1, extent, -1)
				);
			}
			else if (layout == operand_layout::offset)
			{
				subscripts.emplace_back(slice(1, extent, 1));
			}
		}

		if (layout == operand_layout::transposed)
		{
			std::vector<std::size_t> order;
			for (auto axis = rank; axis > 0; --axis)
			{
				order.push_back(axis - 1);
			}
			return permute_axes(storage, make_span(order));
		}
		if (subscripts.empty())
		{
			return array(storage.share_storage(), storage.get_descriptor());
		}
		return subarray(storage, make_span(subscripts));
	}

private:
	static std::size_t place(
		operand_layout layout,
		const std::vector<std::size_t> &extents,
		const std::vector<std::size_t> &index,
		std::size_t axis
	) noexcept
	{
		switch (layout)
		{
		case operand_layout::strided:
			return 2 * index[axis];
		case operand_layout::reversed:
			return extents[axis] - 1 - index[axis];
		case operand_layout::offset:
			return index[axis] + 1;
		default:
			return index[axis];
		}
	}

	std::vector<std::size_t> m_storage_extents;
	std::vector<std::size_t> m_positions;
};

} // namespace detail

/**
 * @brief An operand in device memory, laid out as asked.
 *
 * The values are the operand's, in the order of its indices; a broadcast
 * operand takes those of its first row and repeats them. The storage
 * outside the operand holds the guard.
 */
template <typename T>
array upload_as(
	const execution_context &context,
	const std::vector<std::size_t> &extents,
	operand_layout layout,
	const std::vector<T> &values,
	const T &guard
)
{
	REQUIRE( values.size() == detail::count_elements(extents) );

	if (layout == operand_layout::broadcast && !extents.empty())
	{
		auto row_extents = extents;
		row_extents[0] = 1;
		const std::vector<T> row(
			values.begin(),
			values.begin() + static_cast<std::ptrdiff_t>(
				detail::count_elements(row_extents)
			)
		);
		auto source = upload_as(
			context, row_extents, operand_layout::contiguous, row, guard
		);
		return broadcast_to(source, make_span(extents));
	}

	const detail::operand_placement placement(extents, layout);
	const auto &storage_extents = placement.get_storage_extents();
	std::vector<T> elements(detail::count_elements(storage_extents), guard);
	for (std::size_t i = 0; i < values.size(); ++i)
	{
		elements[placement.get_positions()[i]] = values[i];
	}

	auto storage = upload(
		context,
		array_descriptor(
			strided_layout::make_contiguous_layout(make_span(storage_extents)),
			numerical_type_of<T>::value
		),
		elements
	);
	return detail::operand_placement::view(storage, extents, layout);
}

/**
 * @brief An output that is every other element of a larger array, whose
 * other elements hold a guard.
 */
class guarded_output
{
public:
	template <typename T>
	static guarded_output make(
		const execution_context &context,
		const std::vector<std::size_t> &extents,
		const T &guard
	)
	{
		const detail::operand_placement placement(
			extents, operand_layout::strided
		);
		const auto &storage_extents = placement.get_storage_extents();
		auto storage = upload(
			context,
			array_descriptor(
				strided_layout::make_contiguous_layout(
					make_span(storage_extents)
				),
				numerical_type_of<T>::value
			),
			std::vector<T>(detail::count_elements(storage_extents), guard)
		);
		std::vector<bool> inside(
			detail::count_elements(storage_extents), false
		);
		for (const auto position : placement.get_positions())
		{
			inside[position] = true;
		}
		auto view = detail::operand_placement::view(
			storage, extents, operand_layout::strided
		);
		return guarded_output(
			std::move(storage), std::move(view), std::move(inside)
		);
	}

	array& get_view() noexcept
	{
		return m_view;
	}

	/**
	 * @brief Check that the storage outside the output still holds the
	 * guard.
	 */
	template <typename T>
	void check_guard(const execution_context &context, const T &guard) const
	{
		const auto values = download<T>(context, m_storage);
		REQUIRE( values.size() == m_inside.size() );
		for (std::size_t i = 0; i < values.size(); ++i)
		{
			if (!m_inside[i])
			{
				INFO( "storage element " << i << " outside the output" );
				CHECK( values[i] == guard );
			}
		}
	}

private:
	guarded_output(array storage, array view, std::vector<bool> inside)
		: m_storage(std::move(storage))
		, m_view(std::move(view))
		, m_inside(std::move(inside))
	{
	}

	array m_storage;
	array m_view;
	std::vector<bool> m_inside;
};

/**
 * @brief The base of every case of the conformance suite.
 *
 * Runs on the device of the current conformance_environment. A case writes
 * its inputs on the host and moves them to the device with upload, runs the
 * operation through context, and reads its outputs back with download.
 */
class conformance_fixture
{
public:
	conformance_fixture()
		: m_dispatcher(make_dispatcher(conformance_environment::get_current()))
		, context(
			device_context(
				conformance_environment::get_current().get_session()
			),
			m_dispatcher
		)
	{
	}

private:
	std::shared_ptr<conformance_dispatcher> m_dispatcher;

protected:
	execution_context context;

	array_descriptor make_descriptor(
		std::vector<std::size_t> extents = { 2, 3 },
		numerical_type data_type = numerical_type::float32
	) const
	{
		return array_descriptor(
			strided_layout::make_contiguous_layout(make_span(extents)),
			data_type
		);
	}

	template <typename T>
	array make_host_array(
		const array_descriptor &descriptor,
		const std::vector<T> &values
	) const
	{
		return rexlib::make_host_array(context, descriptor, values);
	}

	template <typename T>
	array upload(
		const array_descriptor &descriptor,
		const std::vector<T> &values
	) const
	{
		return rexlib::upload(context, descriptor, values);
	}

	template <typename T>
	std::vector<T> download(const_array_ref array) const
	{
		return rexlib::download<T>(context, array);
	}

	template <typename T>
	array upload_as(
		const std::vector<std::size_t> &extents,
		operand_layout layout,
		const std::vector<T> &values,
		const T &guard
	) const
	{
		return rexlib::upload_as(context, extents, layout, values, guard);
	}

	template <typename Run>
	void sweep(const std::vector<numerical_type> &types, Run &&run) const
	{
		std::vector<numerical_type> skipped;
		bool has_dispatched = false;
		for (const auto type : types)
		{
			INFO( "element type " << type );
			const auto dispatch_count = m_dispatcher->get_dispatch_count();
			const sweep_scope scope(*m_dispatcher);
			try
			{
				run(type);
			}
			catch (const skipped_operation &)
			{
				skipped.push_back(type);
				continue;
			}

			if (m_dispatcher->get_dispatch_count() != dispatch_count)
			{
				has_dispatched = true;
			}
		}

		report_skipped(skipped, has_dispatched);
	}

private:
	class sweep_scope
	{
	public:
		explicit sweep_scope(conformance_dispatcher &dispatcher) noexcept
			: m_dispatcher(dispatcher)
		{
			m_dispatcher.set_sweeping(true);
		}

		sweep_scope(const sweep_scope &other) = delete;
		sweep_scope(sweep_scope &&other) = delete;

		~sweep_scope()
		{
			m_dispatcher.set_sweeping(false);
		}

		sweep_scope& operator=(const sweep_scope &other) = delete;
		sweep_scope& operator=(sweep_scope &&other) = delete;

	private:
		conformance_dispatcher &m_dispatcher;
	};

	static std::shared_ptr<conformance_dispatcher> make_dispatcher(
		const conformance_environment &environment
	)
	{
		const auto &programs = environment.get_program_service();
		return std::make_shared<conformance_dispatcher>(
			make_eager_dispatcher(programs),
			programs,
			environment.get_unsupported_policy()
		);
	}

	static void report_skipped(
		const std::vector<numerical_type> &skipped,
		bool has_dispatched
	)
	{
		if (skipped.empty())
		{
			return;
		}

		std::ostringstream message;
		message << "Not supported on this device for";
		for (const auto type : skipped)
		{
			message << ' ' << type;
		}
		message << '.';

		if (!has_dispatched)
		{
			SKIP( message.str() );
		}
		WARN( message.str() );
	}

};

} // namespace rexlib
