// SPDX-License-Identifier: GPL-3.0-only

#include "cross_launchers.hpp"

#include "../../loops/elementwise_launch.hpp"
#include "../../numerical/element_types.hpp"
#include "../../numerical/load_store.hpp"

#include <rexlib/backends/portable/programs/linalg/cross_functor.hpp>
#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/numerical/numerical_type_traits.hpp>
#include <rexlib/core/operation/type_rule/type_rule_pivots_in_domain.hpp>
#include <rexlib/ops/linalg/cross_operation.hpp>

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

/// Takes the cross product of one pair of vectors.
template <typename Storage>
class cross_element
{
public:
	cross_element(
		void *result,
		const void *left,
		const void *right,
		const device_core &result_core,
		const device_core &left_core,
		const device_core &right_core
	) noexcept
		: m_result(static_cast<char*>(result))
		, m_left(static_cast<const char*>(left))
		, m_right(static_cast<const char*>(right))
		, m_result_stride(result_core.get_stride(0))
		, m_left_stride(left_core.get_stride(0))
		, m_right_stride(right_core.get_stride(0))
	{
	}

	/// Take the product of the vectors whose first components are at
	/// these offsets, in bytes, and write it where its first component is.
	/// Every component is read before any is written.
	__device__ void operator()(
		const std::array<std::int64_t, 3> &offsets
	) const noexcept
	{
		const auto product = portable::cross_functor()(
			read(m_left + offsets[1], m_left_stride),
			read(m_right + offsets[2], m_right_stride)
		);
		auto *const result = m_result + offsets[0];
		store(reinterpret_cast<Storage*>(result), product[0]);
		store(
			reinterpret_cast<Storage*>(result + m_result_stride),
			product[1]
		);
		store(
			reinterpret_cast<Storage*>(result + 2 * m_result_stride),
			product[2]
		);
	}

private:
	using compute_type = compute_type_t<Storage>;

	/// Read the three components of a vector.
	__device__ static std::array<compute_type, 3> read(
		const char *first,
		std::int64_t stride
	) noexcept
	{
		return {{
			load(reinterpret_cast<const Storage*>(first)),
			load(reinterpret_cast<const Storage*>(first + stride)),
			load(reinterpret_cast<const Storage*>(first + 2 * stride)),
		}};
	}

	char *m_result;
	const char *m_left;
	const char *m_right;
	std::int64_t m_result_stride;
	std::int64_t m_left_stride;
	std::int64_t m_right_stride;
};

template <typename Storage>
void launch_cross(
	cudaStream_t stream,
	const launch_geometry &geometry,
	const flat_layout<3> &layout,
	const std::array<void*, 1> &outputs,
	const std::array<const void*, 2> &inputs,
	const std::array<device_core, 1> &output_cores,
	const std::array<device_core, 2> &input_cores
)
{
	launch_elementwise(
		stream,
		geometry,
		layout,
		cross_element<Storage>(
			outputs[0],
			inputs[0],
			inputs[1],
			output_cores[0],
			input_cores[0],
			input_cores[1]
		)
	);
}

using launcher_type = cross_launchers::table_type::value_type;

template <std::size_t Type>
constexpr launcher_type make_launcher(std::true_type /*admitted*/) noexcept
{
	return &launch_cross<storage_type_t<static_cast<numerical_type>(Type)>>;
}

template <std::size_t Type>
constexpr launcher_type make_launcher(std::false_type /*admitted*/) noexcept
{
	return nullptr;
}

template <std::size_t... Types>
constexpr cross_launchers::table_type make_table(
	std::index_sequence<Types...> /*types*/
) noexcept
{
	using rule_type = ops::cross_operation::type_rule_type;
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

const cross_launchers::table_type& cross_launchers::get() noexcept
{
	static_assert(
		ops::cross_operation::type_rule_type::pivot_count == 1,
		"The type rule of cross must have one pivot."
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
