// SPDX-License-Identifier: GPL-3.0-only

#include "take_along_axis_launchers.hpp"

#include "../../loops/element_word.hpp"
#include "../../loops/elementwise_launch.hpp"
#include "../../numerical/element_types.hpp"

#include <rexlib/backends/portable/programs/indexing/along_axis_position.hpp>
#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/numerical/numerical_type_traits.hpp>
#include <rexlib/core/operation/type_rule/type_rule_pivots_in_domain.hpp>
#include <rexlib/ops/indexing/take_along_axis_operation.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <utility>

namespace rexlib
{
namespace cuda
{

namespace
{

/// Takes one element of a line of the value, as a word of its size.
template <typename Word>
class take_along_axis_element
{
public:
	take_along_axis_element(
		void *result,
		const void *values,
		const void *indices,
		const lookup_core &line
	) noexcept
		: m_result(static_cast<char*>(result))
		, m_values(static_cast<const char*>(values))
		, m_indices(static_cast<const char*>(indices))
		, m_extent(line.get_extent(0))
		, m_stride(line.get_stride(0))
	{
	}

	/// Take the element whose result, line and index are at these offsets,
	/// in bytes.
	__device__ void operator()(
		const std::array<std::int64_t, 3> &offsets
	) const noexcept
	{
		const auto index =
			*reinterpret_cast<const std::int64_t*>(m_indices + offsets[2]);
		const auto position = portable::along_axis_position(index, m_extent);
		*reinterpret_cast<Word*>(m_result + offsets[0]) =
			*reinterpret_cast<const Word*>(
				m_values + offsets[1] + position * m_stride
			);
	}

private:
	char *m_result;
	const char *m_values;
	const char *m_indices;
	std::int64_t m_extent;
	std::int64_t m_stride;
};

template <typename Word>
void launch_take_along_axis(
	cudaStream_t stream,
	const launch_geometry &geometry,
	const flat_layout<3> &layout,
	const std::array<void*, 1> &outputs,
	const std::array<const void*, 2> &inputs,
	const std::array<lookup_core, 2> &cores
)
{
	launch_elementwise(
		stream,
		geometry,
		layout,
		take_along_axis_element<Word>(
			outputs[0],
			inputs[0],
			inputs[1],
			cores[0]
		)
	);
}

using launcher_type = take_along_axis_launchers::table_type::value_type;

template <std::size_t Type>
constexpr launcher_type make_launcher(std::true_type /*admitted*/) noexcept
{
	using storage = storage_type_t<static_cast<numerical_type>(Type)>;
	return &launch_take_along_axis<element_word_t<sizeof(storage)>>;
}

template <std::size_t Type>
constexpr launcher_type make_launcher(std::false_type /*admitted*/) noexcept
{
	return nullptr;
}

template <std::size_t... Types>
constexpr take_along_axis_launchers::table_type make_table(
	std::index_sequence<Types...> /*types*/
) noexcept
{
	using rule_type = ops::take_along_axis_operation::type_rule_type;
	return {{
		make_launcher<Types>(
			std::integral_constant<
				bool,
				type_rule_pivots_in_domain<
					typename rule_type::pivot_list_type,
					type_list<
						typename native_type_of<
							static_cast<numerical_type>(Types)
						>::type
					>
				>::value
			>()
		)...
	}};
}

} // anonymous namespace

const take_along_axis_launchers::table_type&
take_along_axis_launchers::get() noexcept
{
	static_assert(
		ops::take_along_axis_operation::type_rule_type::pivot_count == 1,
		"The type rule of take_along_axis must have one pivot."
	);
	static constexpr table_type table = make_table(
		std::make_index_sequence<
			static_cast<std::size_t>(numerical_type::count)
		>()
	);
	return table;
}

} // namespace cuda
} // namespace rexlib
