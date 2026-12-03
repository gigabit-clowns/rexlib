// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/layout/dynamic_subscript.hpp>
#include <rexlib/core/layout/slice.hpp>
#include <rexlib/core/layout/subscript_tags.hpp>

#include <nanobind/nanobind.h>

#include <cstddef>

namespace nanobind
{
namespace detail
{

/**
 * Loads a dynamic_subscript from an int, which indexes an axis away, a
 * bound Slice, an Ellipsis or None, which introduces a new axis. It is never
 * cast to Python.
 */
template <>
struct type_caster<rexlib::dynamic_subscript>
{
	NB_TYPE_CASTER(
		rexlib::dynamic_subscript,
		const_name("int | ") + make_caster<rexlib::slice>::Name +
			const_name(" | types.EllipsisType | None")
	)

	type_caster() noexcept
		: value(rexlib::ellipsis())
	{
	}

	bool from_python(handle src, uint32_t flags, cleanup_list *cleanup) noexcept
	{
		if (src.is_none())
		{
			value = rexlib::new_axis();
			return true;
		}

		if (src.ptr() == Py_Ellipsis)
		{
			value = rexlib::ellipsis();
			return true;
		}

		make_caster<rexlib::slice> slice_caster;
		if (
			slice_caster.from_python(
				src,
				flags_for_local_caster<rexlib::slice&>(flags),
				cleanup
			) &&
			slice_caster.template can_cast<rexlib::slice&>()
		)
		{
			value = slice_caster.operator rexlib::slice&();
			return true;
		}

		make_caster<std::ptrdiff_t> index_caster;
		if (
			index_caster.from_python(
				src,
				flags_for_local_caster<std::ptrdiff_t>(flags),
				cleanup
			)
		)
		{
			value = index_caster.value;
			return true;
		}

		return false;
	}
};

} // namespace detail
} // namespace nanobind
