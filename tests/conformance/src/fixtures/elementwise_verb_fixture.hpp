// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "conformance_fixture.hpp"
#include "verb_type_sweep.hpp"

#include <catch2/catch_test_macros.hpp>

#include <rexlib/core/ndarray/const_array_ref.hpp>
#include <rexlib/core/numerical/numerical_cast.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/numerical/numerical_type_traits.hpp>

#include <cstddef>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace rexlib
{
namespace test
{

/**
 * @brief Fixture driving an elementwise verb across every numerical type.
 *
 * Each driver sweeps all of numerical_type, running the verb and comparing
 * against a reference for the types the operation's rule admits, and
 * asserting a rejection for the types it does not. Both halves are decided
 * by the rule, so a test states what the operation computes and never
 * restates which types it accepts.
 *
 * A case names a few values for each operand, which are laid over its
 * elements in turn, and a reference that computes an element of the result
 * from the elements of the inputs. Two operands given lists of coprime
 * lengths meet in every pairing. Every admitted type runs once with all the
 * inputs in each operand_layout, once with each input in a layout of its
 * own, and once with contiguous inputs into outputs that are strided views
 * of larger arrays, whose other elements must keep their guard. An element
 * read from the wrong place, or written to one, changes the result.
 */
class elementwise_verb_fixture : public conformance_fixture
{
protected:
	/// Number of elements every operand in these drivers holds.
	static const std::size_t element_count = 6;

	/**
	 * @brief Build a contiguous operand whose elements all take one value,
	 * for a case that calls a verb itself.
	 */
	template <typename T>
	array make_operand(element_value value) const
	{
		return upload(
			make_descriptor(operand_extents(), numerical_type_of<T>::value),
			std::vector<T>(element_count, value.as<T>())
		);
	}

	/**
	 * @brief Check a one input verb across every numerical type.
	 *
	 * @tparam Op The operation the verb dispatches.
	 * @tparam Restriction Domain this case is confined to, for a property
	 * that only holds over part of the operation's own domain.
	 * @param verb The verb under test.
	 * @param x The values of the input.
	 * @param reference Called with an element of the input, widened, giving
	 * that of the result. Only instantiated for the types the operation
	 * admits, so it may use operators the rejected types do not have.
	 * @param mode How closely the result must match.
	 */
	template <
		typename Op,
		typename Restriction = any_type_domain,
		typename Verb,
		typename Reference
	>
	void check_unary(
		Verb &&verb,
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
						this->template run_unary<Op, pivot_type>(
							detail::select_case<Op, Restriction, pivot_type>(),
							verb,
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

	/**
	 * @brief Check a two input verb across every numerical type.
	 *
	 * @tparam Op The operation the verb dispatches.
	 * @tparam Restriction Domain this case is confined to.
	 * @param verb The verb under test.
	 * @param x The values of the first input.
	 * @param y The values of the second input.
	 * @param reference Called with an element of each input, widened.
	 * @param mode How closely the result must match.
	 */
	template <
		typename Op,
		typename Restriction = any_type_domain,
		typename Verb,
		typename Reference
	>
	void check_binary(
		Verb &&verb,
		const element_values &x,
		const element_values &y,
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
						this->template run_binary<Op, pivot_type>(
							detail::select_case<Op, Restriction, pivot_type>(),
							verb,
							x,
							y,
							reference,
							mode
						);
					},
					type
				);
			}
		);
	}

	/**
	 * @brief Check a three input verb across every numerical type.
	 *
	 * @tparam Op The operation the verb dispatches.
	 * @tparam Restriction Domain this case is confined to.
	 * @param verb The verb under test.
	 * @param x The values of the first input.
	 * @param y The values of the second input.
	 * @param z The values of the third input.
	 * @param reference Called with an element of each input, widened.
	 * @param mode How closely the result must match.
	 */
	template <
		typename Op,
		typename Restriction = any_type_domain,
		typename Verb,
		typename Reference
	>
	void check_ternary(
		Verb &&verb,
		const element_values &x,
		const element_values &y,
		const element_values &z,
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
						this->template run_ternary<Op, pivot_type>(
							detail::select_case<Op, Restriction, pivot_type>(),
							verb,
							x,
							y,
							z,
							reference,
							mode
						);
					},
					type
				);
			}
		);
	}

	/**
	 * @brief Check a one input, two output verb across every type.
	 *
	 * @tparam Op The operation the verb dispatches.
	 * @tparam Restriction Domain this case is confined to.
	 * @param verb The verb under test, returning both results as a pair.
	 * @param x The values of the input.
	 * @param first_reference Called with an element of the input, widened,
	 * giving that of the first result.
	 * @param second_reference The same, for the second result.
	 * @param mode How closely the results must match.
	 */
	template <
		typename Op,
		typename Restriction = any_type_domain,
		typename Verb,
		typename FirstReference,
		typename SecondReference
	>
	void check_unary_pair(
		Verb &&verb,
		const element_values &x,
		FirstReference &&first_reference,
		SecondReference &&second_reference,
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
						this->template run_unary_pair<Op, pivot_type>(
							detail::select_case<Op, Restriction, pivot_type>(),
							verb,
							x,
							first_reference,
							second_reference,
							mode
						);
					},
					type
				);
			}
		);
	}

	/**
	 * @brief Check a two input, two output verb across every type.
	 *
	 * @tparam Op The operation the verb dispatches.
	 * @tparam Restriction Domain this case is confined to.
	 * @param verb The verb under test, returning both results as a pair.
	 * @param x The values of the first input.
	 * @param y The values of the second input.
	 * @param first_reference Called with an element of each input, widened,
	 * giving that of the first result.
	 * @param second_reference The same, for the second result.
	 * @param mode How closely the results must match.
	 */
	template <
		typename Op,
		typename Restriction = any_type_domain,
		typename Verb,
		typename FirstReference,
		typename SecondReference
	>
	void check_binary_pair(
		Verb &&verb,
		const element_values &x,
		const element_values &y,
		FirstReference &&first_reference,
		SecondReference &&second_reference,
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
						this->template run_binary_pair<Op, pivot_type>(
							detail::select_case<Op, Restriction, pivot_type>(),
							verb,
							x,
							y,
							first_reference,
							second_reference,
							mode
						);
					},
					type
				);
			}
		);
	}

	static std::vector<std::size_t> operand_extents()
	{
		return { 2, 3 };
	}

private:
	/**
	 * @brief One run of a case: the layout of each input, and whether the
	 * outputs are given as strided views.
	 */
	class layout_run
	{
	public:
		layout_run(std::size_t index, std::size_t input_count) noexcept
			: m_index(index)
			, m_input_count(input_count)
		{
		}

		/**
		 * @brief The runs of a case with a number of inputs.
		 *
		 * One per layout, one with each input in a layout of its own when
		 * there are several, and one into strided outputs.
		 */
		static std::vector<layout_run> all(std::size_t input_count)
		{
			std::vector<layout_run> result;
			const auto count = layouts().size() + (input_count > 1 ? 2 : 1);
			for (std::size_t index = 0; index < count; ++index)
			{
				result.emplace_back(
					index < layouts().size() || input_count > 1 ?
						index :
						index + 1,
					input_count
				);
			}
			return result;
		}

		operand_layout get_input_layout(std::size_t input) const
		{
			const auto &all_layouts = layouts();
			if (m_index < all_layouts.size())
			{
				return all_layouts[m_index];
			}
			if (m_index == all_layouts.size())
			{
				return all_layouts[1 + input % (all_layouts.size() - 1)];
			}
			return operand_layout::contiguous;
		}

		bool has_strided_outputs() const noexcept
		{
			return m_index > layouts().size();
		}

		std::string describe() const
		{
			std::ostringstream description;
			description << "inputs";
			for (std::size_t input = 0; input < m_input_count; ++input)
			{
				description << ' ' << get_input_layout(input);
			}
			if (has_strided_outputs())
			{
				description << ", strided outputs";
			}
			return description.str();
		}

	private:
		static const std::vector<operand_layout>& layouts()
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

		std::size_t m_index;
		std::size_t m_input_count;
	};

	template <typename T>
	array make_input(
		const element_values &values,
		const layout_run &run,
		std::size_t input
	) const
	{
		return upload_as(
			operand_extents(),
			run.get_input_layout(input),
			spread_values<T>(values, element_count),
			guard_value<T>()
		);
	}

	/**
	 * @brief Build an operand of a type the operation rejects.
	 *
	 * Its elements are zero, which every element type holds, whereas the
	 * values a case names may be ones the rejected type cannot hold.
	 */
	template <typename T>
	array make_rejected_operand() const
	{
		return upload(
			make_descriptor(operand_extents(), numerical_type_of<T>::value),
			std::vector<T>(element_count, element_value().as<T>())
		);
	}

	/**
	 * @brief Check one output of a verb against the expected elements.
	 */
	template <typename U>
	void check_output(
		const array &result,
		const std::vector<U> &expected,
		comparison_mode mode
	) const
	{
		const auto &descriptor = result.get_descriptor();
		CHECK( descriptor.get_data_type() == numerical_type_of<U>::value );
		std::vector<std::size_t> extents;
		descriptor.get_layout().get_extents(extents);
		CHECK( extents == operand_extents() );

		const auto values = download<U>(result);
		REQUIRE( values.size() == expected.size() );
		for (std::size_t i = 0; i < values.size(); ++i)
		{
			INFO( "element " << i );
			detail::element_checker<U>::apply(values[i], expected[i], mode);
		}
	}

	/**
	 * @brief Call a one output verb for a run, and check its result.
	 *
	 * @param call Called with the output to reuse, or null.
	 */
	template <typename U, typename Call>
	void check_run(
		const layout_run &run,
		Call &&call,
		const std::vector<U> &expected,
		comparison_mode mode
	) const
	{
		if (!run.has_strided_outputs())
		{
			check_output<U>(call(nullptr), expected, mode);
			return;
		}

		auto out = guarded_output::make(
			context, operand_extents(), guard_value<U>()
		);
		const auto result = call(&out.get_view());
		CHECK( result.get_storage() == out.get_view().get_storage() );
		check_output<U>(result, expected, mode);
		out.check_guard(context, guard_value<U>());
	}

	/**
	 * @brief Call a two output verb for a run, and check its results.
	 *
	 * @param call Called with the outputs to reuse, or nulls.
	 */
	template <typename U, typename V, typename Call>
	void check_pair_run(
		const layout_run &run,
		Call &&call,
		const std::vector<U> &first_expected,
		const std::vector<V> &second_expected,
		comparison_mode mode
	) const
	{
		if (!run.has_strided_outputs())
		{
			const auto results = call(nullptr, nullptr);
			check_output<U>(results.first, first_expected, mode);
			check_output<V>(results.second, second_expected, mode);
			return;
		}

		auto first_out = guarded_output::make(
			context, operand_extents(), guard_value<U>()
		);
		auto second_out = guarded_output::make(
			context, operand_extents(), guard_value<V>()
		);
		const auto results =
			call(&first_out.get_view(), &second_out.get_view());
		CHECK(
			results.first.get_storage() ==
			first_out.get_view().get_storage()
		);
		CHECK(
			results.second.get_storage() ==
			second_out.get_view().get_storage()
		);
		check_output<U>(results.first, first_expected, mode);
		check_output<V>(results.second, second_expected, mode);
		first_out.check_guard(context, guard_value<U>());
		second_out.check_guard(context, guard_value<V>());
	}

	// A type the case restricted itself away from costs nothing at all.
	template <typename Op, typename T, typename... Args>
	void run_unary(detail::skip_case, Args&&...) const
	{
	}

	template <typename Op, typename T, typename... Args>
	void run_binary(detail::skip_case, Args&&...) const
	{
	}

	template <typename Op, typename T, typename... Args>
	void run_ternary(detail::skip_case, Args&&...) const
	{
	}

	template <typename Op, typename T, typename... Args>
	void run_binary_pair(detail::skip_case, Args&&...) const
	{
	}

	template <typename Op, typename T, typename... Args>
	void run_unary_pair(detail::skip_case, Args&&...) const
	{
	}

	template <typename Op, typename T, typename Verb, typename Reference>
	void run_unary(
		detail::run_case,
		Verb &verb,
		const element_values &x,
		Reference &reference,
		comparison_mode mode
	) const
	{
		using operands = operand_element_types<Op, T>;
		using input_type = typename operands::template input_type<0>;
		using output_type = typename operands::template output_type<0>;

		for (const auto &run : layout_run::all(1))
		{
			INFO( run.describe() );
			auto input = make_input<input_type>(x, run, 0);
			const auto input_values = download<input_type>(input);

			std::vector<output_type> expected;
			for (std::size_t i = 0; i < element_count; ++i)
			{
				expected.push_back(
					stored_as<output_type>(
						reference(widen(input_values[i]))
					)
				);
			}

			check_run<output_type>(
				run,
				[&](array *out)
				{
					return verb(const_array_ref(input), context, out);
				},
				expected,
				mode
			);
		}
	}

	template <typename Op, typename T, typename Verb, typename Reference>
	void run_unary(
		detail::reject_case,
		Verb &verb,
		const element_values &,
		Reference &,
		comparison_mode
	) const
	{
		using operands = operand_element_types<Op, T>;
		using input_type = typename operands::template input_type<0>;

		auto operand = make_rejected_operand<input_type>();

		CHECK_THROWS_AS(
			verb(const_array_ref(operand), context, nullptr),
			std::invalid_argument
		);
	}

	template <typename Op, typename T, typename Verb, typename Reference>
	void run_binary(
		detail::run_case,
		Verb &verb,
		const element_values &x,
		const element_values &y,
		Reference &reference,
		comparison_mode mode
	) const
	{
		using operands = operand_element_types<Op, T>;
		using left_type = typename operands::template input_type<0>;
		using right_type = typename operands::template input_type<1>;
		using output_type = typename operands::template output_type<0>;

		for (const auto &run : layout_run::all(2))
		{
			INFO( run.describe() );
			auto left = make_input<left_type>(x, run, 0);
			auto right = make_input<right_type>(y, run, 1);
			const auto left_values = download<left_type>(left);
			const auto right_values = download<right_type>(right);

			std::vector<output_type> expected;
			for (std::size_t i = 0; i < element_count; ++i)
			{
				expected.push_back(
					stored_as<output_type>(
						reference(
							widen(left_values[i]),
							widen(right_values[i])
						)
					)
				);
			}

			check_run<output_type>(
				run,
				[&](array *out)
				{
					return verb(
						const_array_ref(left),
						const_array_ref(right),
						context,
						out
					);
				},
				expected,
				mode
			);
		}
	}

	template <typename Op, typename T, typename Verb, typename Reference>
	void run_binary(
		detail::reject_case,
		Verb &verb,
		const element_values &,
		const element_values &,
		Reference &,
		comparison_mode
	) const
	{
		using operands = operand_element_types<Op, T>;
		using left_type = typename operands::template input_type<0>;
		using right_type = typename operands::template input_type<1>;

		auto left = make_rejected_operand<left_type>();
		auto right = make_rejected_operand<right_type>();

		CHECK_THROWS_AS(
			verb(
				const_array_ref(left),
				const_array_ref(right),
				context,
				nullptr
			),
			std::invalid_argument
		);
	}

	template <typename Op, typename T, typename Verb, typename Reference>
	void run_ternary(
		detail::run_case,
		Verb &verb,
		const element_values &x,
		const element_values &y,
		const element_values &z,
		Reference &reference,
		comparison_mode mode
	) const
	{
		using operands = operand_element_types<Op, T>;
		using first_type = typename operands::template input_type<0>;
		using second_type = typename operands::template input_type<1>;
		using third_type = typename operands::template input_type<2>;
		using output_type = typename operands::template output_type<0>;

		for (const auto &run : layout_run::all(3))
		{
			INFO( run.describe() );
			auto first = make_input<first_type>(x, run, 0);
			auto second = make_input<second_type>(y, run, 1);
			auto third = make_input<third_type>(z, run, 2);
			const auto first_values = download<first_type>(first);
			const auto second_values = download<second_type>(second);
			const auto third_values = download<third_type>(third);

			std::vector<output_type> expected;
			for (std::size_t i = 0; i < element_count; ++i)
			{
				expected.push_back(
					stored_as<output_type>(
						reference(
							widen(first_values[i]),
							widen(second_values[i]),
							widen(third_values[i])
						)
					)
				);
			}

			check_run<output_type>(
				run,
				[&](array *out)
				{
					return verb(
						const_array_ref(first),
						const_array_ref(second),
						const_array_ref(third),
						context,
						out
					);
				},
				expected,
				mode
			);
		}
	}

	template <typename Op, typename T, typename Verb, typename Reference>
	void run_ternary(
		detail::reject_case,
		Verb &verb,
		const element_values &,
		const element_values &,
		const element_values &,
		Reference &,
		comparison_mode
	) const
	{
		using operands = operand_element_types<Op, T>;
		using first_type = typename operands::template input_type<0>;
		using second_type = typename operands::template input_type<1>;
		using third_type = typename operands::template input_type<2>;

		auto first = make_rejected_operand<first_type>();
		auto second = make_rejected_operand<second_type>();
		auto third = make_rejected_operand<third_type>();

		CHECK_THROWS_AS(
			verb(
				const_array_ref(first),
				const_array_ref(second),
				const_array_ref(third),
				context,
				nullptr
			),
			std::invalid_argument
		);
	}

	template <
		typename Op,
		typename T,
		typename Verb,
		typename FirstReference,
		typename SecondReference
	>
	void run_unary_pair(
		detail::run_case,
		Verb &verb,
		const element_values &x,
		FirstReference &first_reference,
		SecondReference &second_reference,
		comparison_mode mode
	) const
	{
		using operands = operand_element_types<Op, T>;
		using input_type = typename operands::template input_type<0>;
		using first_type = typename operands::template output_type<0>;
		using second_type = typename operands::template output_type<1>;

		for (const auto &run : layout_run::all(1))
		{
			INFO( run.describe() );
			auto input = make_input<input_type>(x, run, 0);
			const auto input_values = download<input_type>(input);

			std::vector<first_type> first_expected;
			std::vector<second_type> second_expected;
			for (std::size_t i = 0; i < element_count; ++i)
			{
				const auto widened = widen(input_values[i]);
				first_expected.push_back(
					stored_as<first_type>(first_reference(widened))
				);
				second_expected.push_back(
					stored_as<second_type>(second_reference(widened))
				);
			}

			check_pair_run<first_type, second_type>(
				run,
				[&](array *first_out, array *second_out)
				{
					return verb(
						const_array_ref(input),
						context,
						first_out,
						second_out
					);
				},
				first_expected,
				second_expected,
				mode
			);
		}
	}

	template <
		typename Op,
		typename T,
		typename Verb,
		typename FirstReference,
		typename SecondReference
	>
	void run_unary_pair(
		detail::reject_case,
		Verb &verb,
		const element_values &,
		FirstReference &,
		SecondReference &,
		comparison_mode
	) const
	{
		using operands = operand_element_types<Op, T>;
		using input_type = typename operands::template input_type<0>;

		auto operand = make_rejected_operand<input_type>();

		CHECK_THROWS_AS(
			verb(const_array_ref(operand), context, nullptr, nullptr),
			std::invalid_argument
		);
	}

	template <
		typename Op,
		typename T,
		typename Verb,
		typename FirstReference,
		typename SecondReference
	>
	void run_binary_pair(
		detail::run_case,
		Verb &verb,
		const element_values &x,
		const element_values &y,
		FirstReference &first_reference,
		SecondReference &second_reference,
		comparison_mode mode
	) const
	{
		using operands = operand_element_types<Op, T>;
		using left_type = typename operands::template input_type<0>;
		using right_type = typename operands::template input_type<1>;
		using first_type = typename operands::template output_type<0>;
		using second_type = typename operands::template output_type<1>;

		for (const auto &run : layout_run::all(2))
		{
			INFO( run.describe() );
			auto left = make_input<left_type>(x, run, 0);
			auto right = make_input<right_type>(y, run, 1);
			const auto left_values = download<left_type>(left);
			const auto right_values = download<right_type>(right);

			std::vector<first_type> first_expected;
			std::vector<second_type> second_expected;
			for (std::size_t i = 0; i < element_count; ++i)
			{
				const auto widened_left = widen(left_values[i]);
				const auto widened_right = widen(right_values[i]);
				first_expected.push_back(
					stored_as<first_type>(
						first_reference(widened_left, widened_right)
					)
				);
				second_expected.push_back(
					stored_as<second_type>(
						second_reference(widened_left, widened_right)
					)
				);
			}

			check_pair_run<first_type, second_type>(
				run,
				[&](array *first_out, array *second_out)
				{
					return verb(
						const_array_ref(left),
						const_array_ref(right),
						context,
						first_out,
						second_out
					);
				},
				first_expected,
				second_expected,
				mode
			);
		}
	}

	template <
		typename Op,
		typename T,
		typename Verb,
		typename FirstReference,
		typename SecondReference
	>
	void run_binary_pair(
		detail::reject_case,
		Verb &verb,
		const element_values &,
		const element_values &,
		FirstReference &,
		SecondReference &,
		comparison_mode
	) const
	{
		using operands = operand_element_types<Op, T>;
		using left_type = typename operands::template input_type<0>;
		using right_type = typename operands::template input_type<1>;

		auto left = make_rejected_operand<left_type>();
		auto right = make_rejected_operand<right_type>();

		CHECK_THROWS_AS(
			verb(
				const_array_ref(left),
				const_array_ref(right),
				context,
				nullptr,
				nullptr
			),
			std::invalid_argument
		);
	}
};

} // namespace test
} // namespace rexlib
