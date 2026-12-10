// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "conformance_fixture.hpp"
#include "verb_type_sweep.hpp"

#include <catch2/catch_test_macros.hpp>

#include <rexlib/core/ndarray/const_array_ref.hpp>
#include <rexlib/core/numerical/numerical_cast.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/numerical/numerical_type_traits.hpp>

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <type_traits>
#include <vector>

namespace rexlib
{
namespace test
{

/**
 * @brief Fixture driving a reduction verb across every numerical type.
 *
 * Sweeps all of numerical_type, running the verb and comparing against a
 * reference for the types the operation's rule admits, and asserting a
 * rejection for the types it does not. Both halves are decided by the rule,
 * so a test states what the operation computes and never restates which
 * types it accepts.
 *
 * A case names a few values for the input, which are laid over its
 * elements in turn, and a reference that computes an output from the
 * elements folded into it.
 */
class reduction_verb_fixture : public conformance_fixture
{
protected:
	/**
	 * @brief The shape every reduction verb has.
	 *
	 * Spelled out rather than deduced because each verb is an overload set,
	 * carrying a reduce-these-axes overload alongside a reduce-everything
	 * one. Naming the signature is what picks the former.
	 */
	using verb_type = array (*)(
		const_array_ref,
		span<const std::ptrdiff_t>,
		bool,
		const execution_context&,
		array*
	);

	/**
	 * @brief Extents of the input the drivers build.
	 *
	 * Three axes of different extents, so that reducing over one of them
	 * cannot be confused with reducing over another, and so that both
	 * orientations of the loop are exercised: reducing the last axis walks
	 * the reduced elements contiguously, reducing the first walks the
	 * surviving ones contiguously.
	 *
	 * @return std::vector<std::size_t> The extents.
	 */
	static std::vector<std::size_t> input_extents()
	{
		return { 2, 3, 4 };
	}

	/**
	 * @brief Build a constant operand of a given element type.
	 *
	 * @tparam T The element type.
	 * @param extents The extents of the operand.
	 * @param value The value every element takes.
	 * @return array The operand.
	 */
	template <typename T>
	array make_operand(
		std::vector<std::size_t> extents,
		element_value value
	) const
	{
		const auto descriptor =
			make_descriptor(std::move(extents), numerical_type_of<T>::value);
		const auto count =
			descriptor.get_layout().compute_storage_requirement();
		return upload(descriptor, std::vector<T>(count, value.as<T>()));
	}

	/**
	 * @brief Build an operand of a type the operation rejects.
	 *
	 * Its elements are zero, which every element type holds, whereas the
	 * value a case names may be one the rejected type cannot hold.
	 *
	 * @tparam T The element type.
	 * @return array The operand, of input_extents().
	 */
	template <typename T>
	array make_rejected_operand() const
	{
		return make_operand<T>(input_extents(), element_value());
	}

	/**
	 * @brief Build an operand holding a given sequence of values.
	 *
	 * A constant operand cannot tell an extremum from an average or from the
	 * first element it met, so the cases that pin what a fold actually
	 * chooses need an operand whose elements differ.
	 *
	 * @tparam T The element type.
	 * @param extents The extents of the operand.
	 * @param values One value per element, in memory order. Each carries an
	 * imaginary part, so one list serves a real and a complex operand alike.
	 * @return array The operand.
	 */
	template <typename T>
	array make_sequence_operand(
		std::vector<std::size_t> extents,
		const std::vector<element_value> &values
	) const
	{
		std::vector<T> elements;
		elements.reserve(values.size());
		for (const auto &value : values)
		{
			elements.push_back(value.as<T>());
		}

		return upload(
			make_descriptor(std::move(extents), numerical_type_of<T>::value),
			elements
		);
	}

	/**
	 * @brief Check an output element by element.
	 *
	 * @tparam U The element type the output is expected to have.
	 * @param result The output array.
	 * @param extents The extents the output is expected to have.
	 * @param expected One value per element, in memory order.
	 */
	template <typename U>
	void check_values(
		const array &result,
		const std::vector<std::size_t> &extents,
		const std::vector<element_value> &expected
	) const
	{
		const auto data_type = numerical_type_of<U>::value;
		CHECK( result.get_descriptor() == make_descriptor(extents, data_type) );

		const auto values = download<U>(result);
		REQUIRE( values.size() == expected.size() );
		for (std::size_t i = 0; i < expected.size(); ++i)
		{
			INFO( "element " << i );
			CHECK( values[i] == expected[i].as<U>() );
		}
	}

	/**
	 * @brief The shape a reduction over these axes leaves behind.
	 *
	 * @param extents The extents of the input.
	 * @param axes The axes being reduced, ascending and non negative.
	 * @param keep_dimensions Whether the reduced axes are kept at one.
	 * @return std::vector<std::size_t> The expected output extents.
	 */
	static std::vector<std::size_t> output_extents(
		const std::vector<std::size_t> &extents,
		const std::vector<std::ptrdiff_t> &axes,
		bool keep_dimensions
	)
	{
		std::vector<std::size_t> result;
		for (std::size_t i = 0; i < extents.size(); ++i)
		{
			const auto reduced = std::find(
				axes.cbegin(),
				axes.cend(),
				static_cast<std::ptrdiff_t>(i)
			) != axes.cend();

			if (!reduced)
			{
				result.push_back(extents[i]);
			}
			else if (keep_dimensions)
			{
				result.push_back(1);
			}
		}

		return result;
	}

	/**
	 * @brief Check a one input reduction verb across every numerical type.
	 *
	 * Every admitted type runs once with the input in each operand_layout,
	 * and once into an output that is a strided view of a larger array,
	 * whose other elements must keep their guard.
	 *
	 * @tparam Op The operation the verb dispatches.
	 * @tparam Restriction Domain this case is confined to, for a property
	 * that only holds over part of the operation's own domain.
	 * @param verb The verb under test.
	 * @param axes The axes to reduce, ascending and non negative.
	 * @param keep_dimensions Whether the reduced axes are kept at one.
	 * @param x The values of the input, laid over its elements in turn.
	 * @param reference Called with the widened elements folded into an
	 * output, in the order of their indices, giving that output. Only
	 * instantiated for the types the operation admits, so it may use
	 * operators the rejected types do not have.
	 * @param mode How closely the result must match.
	 */
	template <
		typename Op,
		typename Restriction = any_type_domain,
		typename Reference
	>
	void check_reduction(
		verb_type verb,
		std::vector<std::ptrdiff_t> axes,
		bool keep_dimensions,
		const element_values &x,
		Reference &&reference,
		comparison_mode mode = comparison_mode::exact
	) const
	{
		sweep(
			all_numerical_types(),
			[&](numerical_type type)
			{
				dispatch_numerical_types(
					[&](auto tag)
					{
						using pivot_type = typename decltype(tag)::type;
						this->template run_reduction<Op, pivot_type>(
							detail::select_case<Op, Restriction, pivot_type>(),
							verb,
							axes,
							keep_dimensions,
							x,
							reference,
							mode
						);
					},
					type
				);
			}
		);
	}

private:
	/**
	 * @brief The elements of an input folded into each output of a
	 * reduction, in the order of their indices.
	 */
	template <typename T>
	static std::vector<std::vector<T>> fold_groups(
		const std::vector<T> &values,
		const std::vector<std::size_t> &extents,
		const std::vector<std::ptrdiff_t> &axes
	)
	{
		std::vector<bool> reduced(extents.size(), false);
		for (const auto axis : axes)
		{
			reduced[static_cast<std::size_t>(axis)] = true;
		}

		std::size_t group_count = 1;
		for (std::size_t axis = 0; axis < extents.size(); ++axis)
		{
			if (!reduced[axis])
			{
				group_count *= extents[axis];
			}
		}

		std::vector<std::vector<T>> result(group_count);
		std::vector<std::size_t> index(extents.size(), 0);
		for (const auto &value : values)
		{
			std::size_t group = 0;
			for (std::size_t axis = 0; axis < extents.size(); ++axis)
			{
				if (!reduced[axis])
				{
					group = group * extents[axis] + index[axis];
				}
			}
			result[group].push_back(value);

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

	/**
	 * @brief Check the output of a reduction against the expected elements.
	 */
	template <typename U>
	void check_output(
		const array &result,
		const std::vector<std::size_t> &extents,
		const std::vector<U> &expected,
		comparison_mode mode
	) const
	{
		const auto &descriptor = result.get_descriptor();
		CHECK( descriptor.get_data_type() == numerical_type_of<U>::value );
		std::vector<std::size_t> result_extents;
		descriptor.get_layout().get_extents(result_extents);
		CHECK( result_extents == extents );

		const auto values = download<U>(result);
		REQUIRE( values.size() == expected.size() );
		for (std::size_t i = 0; i < values.size(); ++i)
		{
			INFO( "element " << i );
			detail::element_checker<U>::apply(values[i], expected[i], mode);
		}
	}

	static const std::vector<operand_layout>& input_layouts()
	{
		static const std::vector<operand_layout> result = {
			operand_layout::contiguous,
			operand_layout::strided,
			operand_layout::reversed,
			operand_layout::offset,
			operand_layout::transposed,
			operand_layout::broadcast
		};
		return result;
	}

	// A type the case restricted itself away from costs nothing at all.
	template <typename Op, typename T, typename... Args>
	void run_reduction(detail::skip_case, Args&&...) const
	{
	}

	template <typename Op, typename T, typename Reference>
	void run_reduction(
		detail::run_case,
		verb_type verb,
		const std::vector<std::ptrdiff_t> &axes,
		bool keep_dimensions,
		const element_values &x,
		Reference &reference,
		comparison_mode mode
	) const
	{
		using operands = operand_element_types<Op, T>;
		using input_type = typename operands::template input_type<0>;
		using output_type = typename operands::template output_type<0>;
		using widened_type =
			typename std::decay<decltype(widen(input_type()))>::type;

		const auto extents = input_extents();
		const auto count = rexlib::detail::count_elements(extents);
		const auto result_extents =
			output_extents(extents, axes, keep_dimensions);

		// Every layout of the input, then a contiguous input into a strided
		// output.
		for (std::size_t run = 0; run <= input_layouts().size(); ++run)
		{
			const auto strided_output = run == input_layouts().size();
			const auto layout = strided_output ?
				operand_layout::contiguous :
				input_layouts()[run];
			INFO(
				"input " << layout <<
				(strided_output ? ", strided output" : "")
			);

			auto operand = upload_as(
				extents,
				layout,
				spread_values<input_type>(x, count),
				guard_value<input_type>()
			);
			std::vector<widened_type> widened;
			for (const auto &value : download<input_type>(operand))
			{
				widened.push_back(widen(value));
			}

			std::vector<output_type> expected;
			for (const auto &group : fold_groups(widened, extents, axes))
			{
				expected.push_back(
					stored_as<output_type>(reference(group))
				);
			}

			if (!strided_output)
			{
				const auto result = verb(
					const_array_ref(operand),
					make_span(axes),
					keep_dimensions,
					context,
					nullptr
				);
				check_output<output_type>(
					result, result_extents, expected, mode
				);
				continue;
			}

			auto out = guarded_output::make(
				context, result_extents, guard_value<output_type>()
			);
			const auto result = verb(
				const_array_ref(operand),
				make_span(axes),
				keep_dimensions,
				context,
				&out.get_view()
			);
			CHECK( result.get_storage() == out.get_view().get_storage() );
			check_output<output_type>(result, result_extents, expected, mode);
			out.check_guard(context, guard_value<output_type>());
		}
	}

	template <typename Op, typename T, typename Reference>
	void run_reduction(
		detail::reject_case,
		verb_type verb,
		const std::vector<std::ptrdiff_t> &axes,
		bool keep_dimensions,
		const element_values &,
		Reference&,
		comparison_mode
	) const
	{
		using operands = operand_element_types<Op, T>;
		using input_type = typename operands::template input_type<0>;

		auto operand = make_rejected_operand<input_type>();
		const const_array_ref operand_ref = operand;

		CHECK_THROWS_AS(
			verb(
				operand_ref,
				make_span(axes),
				keep_dimensions,
				context,
				nullptr
			),
			std::invalid_argument
		);
	}
};

} // namespace test
} // namespace rexlib
