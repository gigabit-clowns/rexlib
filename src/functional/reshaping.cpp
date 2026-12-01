// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/functional/reshaping.hpp>

#include <rexlib/functional/creation.hpp>
#include <rexlib/core/ndarray/array_descriptor.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/layout/index.hpp>
#include <rexlib/core/dispatch/execute.hpp>
#include <rexlib/core/hardware/memory_resource_affinity.hpp>
#include <rexlib/ops/assignment/copy_operation.hpp>

#include <core/ndarray/array_implementation.hpp>

#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace rexlib
{

namespace
{

const array_implementation& get_parent(
	const array_implementation *parent,
	const char *function_name
)
{
	if (!parent)
	{
		throw std::invalid_argument(
			std::string(function_name) + ": The input array is not initialized."
		);
	}

	return *parent;
}

/**
 * @brief Build an array over the storage of another one with a new layout.
 *
 * @param parent The array to view into.
 * @param layout The layout of the view.
 * @return std::shared_ptr<const array_implementation> The view. It shares
 * the storage of @p parent and its tracker.
 */
std::shared_ptr<const array_implementation> make_view(
	const array_implementation &parent,
	strided_layout layout
)
{
	return std::make_shared<const array_implementation>(
		parent,
		array_descriptor(
			std::move(layout),
			parent.get_descriptor().get_data_type()
		)
	);
}

/**
 * @brief Build a view of an array whose layout is a transform of the
 * layout of the array.
 *
 * @param parent The array to view into. Null when uninitialized.
 * @param function_name The name reported when @p parent is null.
 * @param transform Called with the layout of @p parent, returns the layout
 * of the view.
 * @return std::shared_ptr<const array_implementation> The view.
 */
template <typename Transform>
std::shared_ptr<const array_implementation> make_transformed_view(
	const array_implementation *parent,
	const char *function_name,
	const Transform &transform
)
{
	const auto &checked = get_parent(parent, function_name);
	return make_view(
		checked,
		transform(checked.get_descriptor().get_layout())
	);
}

std::vector<std::size_t> make_move_axis_order(
	std::size_t rank,
	std::ptrdiff_t source,
	std::ptrdiff_t destination
)
{
	const auto from = sanitize_index(source, rank);
	const auto to = sanitize_index(destination, rank);

	std::vector<std::size_t> order;
	order.reserve(rank);
	for (std::size_t i = 0; i < rank; ++i)
	{
		if (i != from)
		{
			order.push_back(i);
		}
	}
	order.insert(
		std::next(order.begin(), static_cast<std::ptrdiff_t>(to)),
		from
	);

	return order;
}

std::size_t get_element_count(const array_implementation &x)
{
	return x.get_descriptor().get_layout().compute_element_count();
}

} // anonymous namespace

// NOLINTNEXTLINE(misc-const-correctness)
array transpose(array &x)
{
	return array(make_transformed_view(
		x.get_implementation(), "transpose",
		[](const strided_layout &layout) { return layout.transpose(); }
	));
}

const_array transpose(const_array_ref x)
{
	return const_array(make_transformed_view(
		x.get_implementation(), "transpose",
		[](const strided_layout &layout) { return layout.transpose(); }
	));
}

// NOLINTNEXTLINE(misc-const-correctness)
array permute_axes(array &x, span<const std::size_t> order)
{
	return array(make_transformed_view(
		x.get_implementation(), "permute_axes",
		[order](const strided_layout &layout) { return layout.permute(order); }
	));
}

const_array permute_axes(const_array_ref x, span<const std::size_t> order)
{
	return const_array(make_transformed_view(
		x.get_implementation(), "permute_axes",
		[order](const strided_layout &layout) { return layout.permute(order); }
	));
}

// NOLINTNEXTLINE(misc-const-correctness)
array swap_axes(array &x, std::ptrdiff_t axis1, std::ptrdiff_t axis2)
{
	return array(make_transformed_view(
		x.get_implementation(), "swap_axes",
		[axis1, axis2](const strided_layout &layout)
		{
			return layout.matrix_transpose(axis1, axis2);
		}
	));
}

const_array swap_axes(
	const_array_ref x,
	std::ptrdiff_t axis1,
	std::ptrdiff_t axis2
)
{
	return const_array(make_transformed_view(
		x.get_implementation(), "swap_axes",
		[axis1, axis2](const strided_layout &layout)
		{
			return layout.matrix_transpose(axis1, axis2);
		}
	));
}

array matrix_transpose(array &x)
{
	return swap_axes(x, -2, -1);
}

const_array matrix_transpose(const_array_ref x)
{
	return swap_axes(x, -2, -1);
}

// NOLINTNEXTLINE(misc-const-correctness)
array move_axis(array &x, std::ptrdiff_t source, std::ptrdiff_t destination)
{
	return array(make_transformed_view(
		x.get_implementation(), "move_axis",
		[source, destination](const strided_layout &layout)
		{
			const auto order = make_move_axis_order(
				layout.get_rank(), source, destination
			);
			return layout.permute(make_span(order));
		}
	));
}

const_array move_axis(
	const_array_ref x,
	std::ptrdiff_t source,
	std::ptrdiff_t destination
)
{
	return const_array(make_transformed_view(
		x.get_implementation(), "move_axis",
		[source, destination](const strided_layout &layout)
		{
			const auto order = make_move_axis_order(
				layout.get_rank(), source, destination
			);
			return layout.permute(make_span(order));
		}
	));
}

// NOLINTNEXTLINE(misc-const-correctness)
array matrix_diagonal(array &x, std::ptrdiff_t axis1, std::ptrdiff_t axis2)
{
	return array(make_transformed_view(
		x.get_implementation(), "matrix_diagonal",
		[axis1, axis2](const strided_layout &layout)
		{
			return layout.matrix_diagonal(axis1, axis2);
		}
	));
}

const_array matrix_diagonal(
	const_array_ref x,
	std::ptrdiff_t axis1,
	std::ptrdiff_t axis2
)
{
	return const_array(make_transformed_view(
		x.get_implementation(), "matrix_diagonal",
		[axis1, axis2](const strided_layout &layout)
		{
			return layout.matrix_diagonal(axis1, axis2);
		}
	));
}

// NOLINTNEXTLINE(misc-const-correctness)
array squeeze(array &x)
{
	return array(make_transformed_view(
		x.get_implementation(), "squeeze",
		[](const strided_layout &layout) { return layout.squeeze(); }
	));
}

const_array squeeze(const_array_ref x)
{
	return const_array(make_transformed_view(
		x.get_implementation(), "squeeze",
		[](const strided_layout &layout) { return layout.squeeze(); }
	));
}

// NOLINTNEXTLINE(misc-const-correctness)
array squeeze(array &x, span<const std::ptrdiff_t> axes)
{
	return array(make_transformed_view(
		x.get_implementation(), "squeeze",
		[axes](const strided_layout &layout) { return layout.squeeze(axes); }
	));
}

const_array squeeze(const_array_ref x, span<const std::ptrdiff_t> axes)
{
	return const_array(make_transformed_view(
		x.get_implementation(), "squeeze",
		[axes](const strided_layout &layout) { return layout.squeeze(axes); }
	));
}

// NOLINTNEXTLINE(misc-const-correctness)
array expand_dims(array &x, std::ptrdiff_t axis)
{
	return array(make_transformed_view(
		x.get_implementation(), "expand_dims",
		[axis](const strided_layout &layout)
		{
			return layout.expand_dims(axis);
		}
	));
}

const_array expand_dims(const_array_ref x, std::ptrdiff_t axis)
{
	return const_array(make_transformed_view(
		x.get_implementation(), "expand_dims",
		[axis](const strided_layout &layout)
		{
			return layout.expand_dims(axis);
		}
	));
}

// NOLINTNEXTLINE(misc-const-correctness)
array broadcast_to(array &x, span<const std::size_t> extents)
{
	return array(make_transformed_view(
		x.get_implementation(), "broadcast_to",
		[extents](const strided_layout &layout)
		{
			return layout.broadcast_to(extents);
		}
	));
}

const_array broadcast_to(const_array_ref x, span<const std::size_t> extents)
{
	return const_array(make_transformed_view(
		x.get_implementation(), "broadcast_to",
		[extents](const strided_layout &layout)
		{
			return layout.broadcast_to(extents);
		}
	));
}

array reshape(
	// NOLINTNEXTLINE(misc-const-correctness)
	array &x,
	span<const std::size_t> extents,
	const execution_context &context
)
{
	const auto &parent = get_parent(x.get_implementation(), "reshape");

	strided_layout layout;
	if (parent.get_descriptor().get_layout().try_reshape(extents, layout))
	{
		return array(make_view(parent, std::move(layout)));
	}

	return reshape_copy(x, extents, context, nullptr);
}

array reshape_copy(
	const_array_ref x,
	span<const std::size_t> extents,
	const execution_context &context,
	array *out
)
{
	const auto &parent = get_parent(x.get_implementation(), "reshape_copy");
	const auto &input_descriptor = parent.get_descriptor();

	const auto new_layout = strided_layout::make_contiguous_layout(extents);
	const auto count = get_element_count(parent);
	if (new_layout.compute_element_count() != count)
	{
		throw std::invalid_argument(
			"reshape_copy: The extents describe " +
			std::to_string(new_layout.compute_element_count()) +
			" elements but the input array holds " +
			std::to_string(count) + "."
		);
	}

	array result = empty(
		array_descriptor(new_layout, input_descriptor.get_data_type()),
		memory_resource_affinity::device,
		context,
		out
	);

	std::vector<std::size_t> input_extents;
	input_descriptor.get_layout().get_extents(input_extents);

	strided_layout destination_layout;
	const auto reshaped = result.get_descriptor().get_layout().try_reshape(
		make_span(input_extents),
		destination_layout
	);
	if (!reshaped)
	{
		throw std::logic_error(
			"reshape_copy: A contiguous layout could not be reshaped."
		);
	}

	array destination(
		make_view(*result.get_implementation(), std::move(destination_layout))
	);
	execute(
		ops::copy_operation(),
		make_span(&destination, 1),
		make_span(&x, 1),
		context
	);

	return result;
}

array flatten(array &x, const execution_context &context)
{
	const auto count = get_element_count(
		get_parent(x.get_implementation(), "flatten")
	);
	return reshape(x, make_span(&count, 1), context);
}

array flatten_copy(
	const_array_ref x,
	const execution_context &context,
	array *out
)
{
	const auto count = get_element_count(
		get_parent(x.get_implementation(), "flatten_copy")
	);
	return reshape_copy(x, make_span(&count, 1), context, out);
}

} // namespace rexlib
