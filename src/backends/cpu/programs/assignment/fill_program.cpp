// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/assignment/fill_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/skeletons/elementwise/elementwise_program_builder.hpp>
#include <backends/cpu/loops/elementwise_element_adaptor.hpp>
#include <backends/cpu/numerical/load_store.hpp>

namespace rexlib
{
namespace cpu
{

namespace
{

template <typename T>
class fill_kernel
{
public:
	explicit fill_kernel(T value)
		: m_value(value)
	{
	}

	void operator()(T *result) const noexcept
	{
		store(result, m_value);
	}

private:
	T m_value;
};

struct fill_kernel_factory
{
	template <typename T>
	elementwise_element_adaptor<fill_kernel<T>> operator()(
		const ops::fill_operation &operation,
		type_list<T> /*output_types*/,
		type_list<> /*input_types*/
	) const
	{
		return make_elementwise_element_adaptor(
			fill_kernel<T>(scalar_value_cast<T>(operation.get_fill_value()))
		);
	}
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	fill,
	elementwise_program_builder<ops::fill_operation, fill_kernel_factory>
);

} // namespace cpu
} // namespace rexlib
