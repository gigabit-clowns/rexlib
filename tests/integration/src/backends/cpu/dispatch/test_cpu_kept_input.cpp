// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "../fixtures/cpu_execution_context_fixture.hpp"

#include <rexlib/backends/cpu/dispatch/cpu_program_builder.hpp>
#include <rexlib/backends/cpu/hardware/cpu_program.hpp>
#include <rexlib/core/dispatch/execute.hpp>
#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/dispatch/program_cache.hpp>
#include <rexlib/core/dispatch/program_cache_key.hpp>
#include <rexlib/core/dispatch/rule_program_builder.hpp>
#include <rexlib/core/hardware/command_queue.hpp>
#include <rexlib/core/hardware/command_token.hpp>
#include <rexlib/core/hardware/memory_allocator.hpp>
#include <rexlib/core/hardware/memory_resource_affinity.hpp>
#include <rexlib/core/layout/dynamic_subscript.hpp>
#include <rexlib/core/layout/slice.hpp>
#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/ndarray/array_ref.hpp>
#include <rexlib/core/ndarray/const_array.hpp>
#include <rexlib/core/ndarray/const_array_ref.hpp>
#include <rexlib/core/ndarray/host_access.hpp>
#include <rexlib/core/operation/operation_declaration_macros.hpp>
#include <rexlib/core/operation/trivial_operation.hpp>
#include <rexlib/functional/creation.hpp>
#include <rexlib/functional/view.hpp>
#include <rexlib/ops/rules/shape_rules.hpp>
#include <rexlib/ops/rules/type_rules.hpp>

#include <atomic>
#include <cstddef>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

// A program that transforms its input before it uses it, and keeps what it
// made for as long as the input holds the same contents. It is what a
// backend writes to hold an operand in a representation of its own. Here the
// representation is the double of every element, the programs run on the
// queue of the CPU, and the operands are made by the library.

using namespace rexlib;

namespace
{

struct test_component
{
	static const char* get_component() noexcept
	{
		return "rexlib.test";
	}
};

// result = 2 * value, over one dimension of float32.
REXLIB_DECLARE_OPERATION_TRAITS(
	twice,
	test_component,
	REXLIB_OPERANDS("result"),
	REXLIB_OPERANDS("value"),
	ops::unary_elementwise_shape_rule,
	ops::unary_homogeneous_rule<>
);

class twice_operation final
	: public trivial_operation<twice_operation, twice_operation_traits>
{
};

// result = 2 * value + 1, from the same doubles.
REXLIB_DECLARE_OPERATION_TRAITS(
	twice_plus_one,
	test_component,
	REXLIB_OPERANDS("result"),
	REXLIB_OPERANDS("value"),
	ops::unary_elementwise_shape_rule,
	ops::unary_homogeneous_rule<>
);

class twice_plus_one_operation final
	: public trivial_operation<
		twice_plus_one_operation,
		twice_plus_one_operation_traits
	>
{
};

template <typename... Types>
struct float32_alone;

template <typename T>
struct float32_alone<T>
	: std::is_same<T, float32_t>
{
};

// What a test reads from the programs and asks of them.
struct transformation_record
{
	std::atomic<std::size_t> count{0};
	std::atomic<bool> fail_next{false};
};

// Where the elements of a one dimensional operand are in its storage.
struct element_run
{
	std::size_t count;
	std::ptrdiff_t offset;
	std::ptrdiff_t stride;
};

element_run make_element_run(const strided_layout &layout)
{
	std::vector<std::size_t> extents;
	layout.get_extents(extents);
	std::vector<std::ptrdiff_t> strides;
	layout.get_strides(strides);
	if (extents.size() != 1)
	{
		throw std::invalid_argument("Expected an operand of one dimension.");
	}

	return element_run{extents[0], layout.get_offset(), strides[0]};
}

// The transformed input: the double of every element, contiguous. It is
// shared by the programs that read it, which the trackers of the arrays know
// nothing of, so it orders its own readers and writers.
class doubled_input
{
public:
	explicit doubled_input(std::shared_ptr<transformation_record> record)
		: m_record(std::move(record))
	{
	}

	// Run a reader over the doubles of an input, making them first unless
	// they are the ones held.
	template <typename Reader>
	void read(
		const operand_descriptor &source,
		const float32_t *data,
		const Reader &reader
	)
	{
		const std::lock_guard<std::mutex> lock(m_mutex);

		if (!source.has_contents_of(m_source))
		{
			// Nothing is held while the doubles are made, so that a failure
			// leaves nothing standing for an input it no longer matches.
			m_source = operand_descriptor();
			transform(source, data);
			m_source = source;
		}

		reader(m_values);
	}

private:
	std::mutex m_mutex;
	std::shared_ptr<transformation_record> m_record;
	operand_descriptor m_source;
	std::vector<float32_t> m_values;

	void transform(const operand_descriptor &source, const float32_t *data)
	{
		++m_record->count;

		const auto run = make_element_run(source.get_layout());
		m_values.resize(run.count);
		for (std::size_t i = 0; i < run.count; ++i)
		{
			if (i == run.count / 2 && m_record->fail_next.exchange(false))
			{
				throw std::runtime_error("The transformation failed midway.");
			}

			const auto index = static_cast<std::ptrdiff_t>(i);
			m_values[i] = 2 * data[run.offset + index * run.stride];
		}
	}
};

// One per cache: the CPU is one device.
class doubled_input_key final
	: public program_cache_key
{
public:
	std::size_t hash() const noexcept override
	{
		return 0;
	}

	bool equals(const program_cache_key & /*other*/) const noexcept override
	{
		return true;
	}
};

std::shared_ptr<doubled_input> find_doubled_input(
	program_cache *cache,
	const std::shared_ptr<transformation_record> &record
)
{
	if (cache == nullptr)
	{
		return std::make_shared<doubled_input>(record);
	}

	auto result = std::static_pointer_cast<doubled_input>(
		cache->touch(doubled_input_key())
	);
	if (!result)
	{
		result = std::make_shared<doubled_input>(record);
		cache->store(std::make_unique<doubled_input_key>(), result);
	}
	return result;
}

class doubling_program final
	: public cpu::cpu_program
{
public:
	doubling_program(
		std::shared_ptr<doubled_input> doubled,
		operand_descriptor output,
		operand_descriptor input,
		float32_t addend
	)
		: m_doubled(std::move(doubled))
		, m_output(std::move(output))
		, m_input(std::move(input))
		, m_addend(addend)
	{
	}

	void execute(
		span<const std::shared_ptr<buffer>> outputs,
		span<const std::shared_ptr<const buffer>> inputs,
		span<const content_stamp> input_stamps,
		span<const std::shared_ptr<buffer>> /*scratch*/,
		cpu::thread_pool & /*pool*/
	) const override
	{
		// The input as it is in this launch: the layout the program was
		// built for, holding what the command says it holds.
		auto input = m_input;
		input.set_content_stamp(input_stamps[0]);

		const auto *source =
			static_cast<const float32_t*>(inputs[0]->get_host_ptr());
		auto *destination =
			static_cast<float32_t*>(outputs[0]->get_host_ptr());
		const auto run = make_element_run(m_output.get_layout());
		const auto addend = m_addend;

		m_doubled->read(
			input,
			source,
			[destination, run, addend] (const std::vector<float32_t> &doubles)
			{
				for (std::size_t i = 0; i < run.count; ++i)
				{
					const auto index = static_cast<std::ptrdiff_t>(i);
					destination[run.offset + index * run.stride] =
						doubles[i] + addend;
				}
			}
		);
	}

private:
	std::shared_ptr<doubled_input> m_doubled;
	operand_descriptor m_output;
	operand_descriptor m_input;
	float32_t m_addend;
};

struct doubling_plan
{
	operand_descriptor output;
	operand_descriptor input;
};

template <typename Op, int Addend>
class doubling_program_builder final
	: public rule_program_builder<
		doubling_program_builder<Op, Addend>,
		cpu::cpu_program_builder,
		Op,
		float32_alone
	>
{
public:
	explicit doubling_program_builder(
		std::shared_ptr<transformation_record> record
	)
		: m_record(std::move(record))
	{
	}

	doubling_plan make_plan(
		const Op & /*operation*/,
		span<const operand_descriptor> output_descriptors,
		span<const operand_descriptor> input_descriptors
	) const
	{
		return doubling_plan{output_descriptors[0], input_descriptors[0]};
	}

	template <typename Out, typename In>
	std::shared_ptr<program> make_program(
		const Op & /*operation*/,
		doubling_plan &plan,
		type_list<Out> /*output_element_types*/,
		type_list<In> /*input_element_types*/,
		command_queue & /*queue*/,
		program_cache *cache
	) const
	{
		return std::make_shared<doubling_program>(
			find_doubled_input(cache, m_record),
			std::move(plan.output),
			std::move(plan.input),
			static_cast<float32_t>(Addend)
		);
	}

private:
	std::shared_ptr<transformation_record> m_record;
};

std::vector<float32_t> read_elements(const_array_ref source)
{
	// Asked for to read, which waits for the writers and hands nothing out
	// to be written.
	const auto *data =
		static_cast<const float32_t*>(get_host_data(source));
	const auto run = make_element_run(source.get_descriptor().get_layout());

	std::vector<float32_t> result(run.count);
	for (std::size_t i = 0; i < run.count; ++i)
	{
		const auto index = static_cast<std::ptrdiff_t>(i);
		result[i] = data[run.offset + index * run.stride];
	}
	return result;
}

std::vector<float32_t> doubles_of(
	std::vector<float32_t> values,
	float32_t addend = 0
)
{
	for (auto &value : values)
	{
		value = 2 * value + addend;
	}
	return values;
}

class kept_input_fixture
	: public cpu_execution_context_fixture
{
public:
	kept_input_fixture()
		: record(std::make_shared<transformation_record>())
	{
		const auto programs = catalog.get_service<program_service>();
		REQUIRE(
			programs->register_builder(
				std::make_unique<
					doubling_program_builder<twice_operation, 0>
				>(record)
			)
		);
		REQUIRE(
			programs->register_builder(
				std::make_unique<
					doubling_program_builder<twice_plus_one_operation, 1>
				>(record)
			)
		);
	}

protected:
	// first, first + 1, ... made by an operation of the library, so that the
	// contents of the array are known.
	array make_sequence(std::size_t count, float32_t first = 0)
	{
		return arange(
			first,
			first + static_cast<float32_t>(count),
			numerical_type::float32,
			memory_resource_affinity::host,
			context
		);
	}

	std::vector<float32_t> twice(const_array_ref value)
	{
		return read_elements(
			execute_unary(twice_operation(), value, context)
		);
	}

	std::vector<float32_t> twice_plus_one(const_array_ref value)
	{
		return read_elements(
			execute_unary(twice_plus_one_operation(), value, context)
		);
	}

	std::size_t get_transformation_count() const
	{
		return record->count.load();
	}

	std::shared_ptr<transformation_record> record;
};

} // anonymous namespace

TEST_CASE_METHOD(
	kept_input_fixture,
	"A program transforms an input once for as long as nothing writes it",
	"[content_stamp][cpu]"
)
{
	const auto value = make_sequence(8);
	const auto expected = doubles_of(read_elements(value));

	for (std::size_t i = 0; i < 5; ++i)
	{
		CHECK( twice(value) == expected );
	}
	CHECK( twice(value.share_const()) == expected );

	CHECK( get_transformation_count() == 1 );
}

TEST_CASE_METHOD(
	kept_input_fixture,
	"A program transforms an array the dispatcher allocated once",
	"[content_stamp][cpu]"
)
{
	const auto source = make_sequence(8);
	const auto value = execute_unary(twice_operation(), source, context);
	REQUIRE( get_transformation_count() == 1 );
	const auto expected = doubles_of(read_elements(value));

	CHECK( twice(value) == expected );
	CHECK( twice(value) == expected );

	CHECK( get_transformation_count() == 2 );
}

TEST_CASE_METHOD(
	kept_input_fixture,
	"A program transforms an input again after a command writes it",
	"[content_stamp][cpu]"
)
{
	auto value = make_sequence(8);
	REQUIRE( twice(value) == doubles_of(read_elements(value)) );
	REQUIRE( get_transformation_count() == 1 );

	SECTION( "as a whole" )
	{
		fill(value, 3.0F, context);

		CHECK( twice(value) == std::vector<float32_t>(8, 6.0F) );
		CHECK( get_transformation_count() == 2 );
	}

	SECTION( "through a view" )
	{
		const dynamic_subscript last_half(slice(4, 4, 1));
		auto view = subarray(value, make_span(&last_half, 1));
		fill(view, 10.0F, context);

		const std::vector<float32_t> expected =
			{0.0F, 2.0F, 4.0F, 6.0F, 20.0F, 20.0F, 20.0F, 20.0F};
		CHECK( twice(value) == expected );
		CHECK( get_transformation_count() == 2 );
	}

	SECTION( "through an alias" )
	{
		auto alias = value.share();
		fill(alias, 3.0F, context);

		CHECK( twice(value) == std::vector<float32_t>(8, 6.0F) );
		CHECK( get_transformation_count() == 2 );
	}

	// And once more only.
	const auto expected = doubles_of(read_elements(value));
	CHECK( twice(value) == expected );
	CHECK( get_transformation_count() == 2 );
}

TEST_CASE_METHOD(
	kept_input_fixture,
	"A program that writes its own input reads it as it was, and transforms "
	"it again afterwards",
	"[content_stamp][cpu]"
)
{
	auto value = make_sequence(8);
	const auto initial = read_elements(value);
	REQUIRE( twice(value) == doubles_of(initial) );
	REQUIRE( get_transformation_count() == 1 );

	// The doubles kept are those of the input as this launch finds it.
	execute_unary(twice_operation(), value, context, &value);
	CHECK( read_elements(value) == doubles_of(initial) );
	CHECK( get_transformation_count() == 1 );

	CHECK( twice(value) == doubles_of(doubles_of(initial)) );
	CHECK( get_transformation_count() == 2 );
}

TEST_CASE_METHOD(
	kept_input_fixture,
	"A program does not take a view of an array for another",
	"[content_stamp][cpu]"
)
{
	const auto value = make_sequence(8);
	const dynamic_subscript first_half(slice(0, 4, 1));
	const dynamic_subscript last_half(slice(4, 4, 1));
	const auto head = subarray(value, make_span(&first_half, 1));
	const auto tail = subarray(value, make_span(&last_half, 1));

	// Both views have the same extents and the stamp of the same memory.
	const std::vector<float32_t> head_doubles = {0.0F, 2.0F, 4.0F, 6.0F};
	const std::vector<float32_t> tail_doubles = {8.0F, 10.0F, 12.0F, 14.0F};
	CHECK( twice(head) == head_doubles );
	CHECK( twice(tail) == tail_doubles );
	CHECK( twice(head) == head_doubles );
	CHECK( twice(head) == head_doubles );

	CHECK( get_transformation_count() == 3 );
}

TEST_CASE_METHOD(
	kept_input_fixture,
	"A program keeps nothing of an input that was handed out to be written",
	"[content_stamp][cpu]"
)
{
	auto value = make_sequence(8);
	auto expected = doubles_of(read_elements(value));
	REQUIRE( twice(value) == expected );
	REQUIRE( twice(value) == expected );
	REQUIRE( get_transformation_count() == 1 );

	auto *data = static_cast<float32_t*>(get_host_data(array_ref(value)));
	CHECK( twice(value) == expected );
	CHECK( get_transformation_count() == 2 );

	// Nothing tells the library of this write.
	data[0] = 100.0F;
	expected[0] = 200.0F;
	CHECK( twice(value) == expected );
	CHECK( get_transformation_count() == 3 );
}

TEST_CASE_METHOD(
	kept_input_fixture,
	"A program keeps nothing of an input over storage that was supplied",
	"[content_stamp][cpu]"
)
{
	const auto descriptor = make_descriptor({ 8 });
	const auto &device_context = context.get_device_context();
	const auto &allocator =
		device_context.get_allocator(memory_resource_affinity::host);
	command_token pending;
	const auto storage = allocator->allocate(
		compute_storage_requirement(descriptor),
		alignof(float32_t),
		device_context.get_active_queue().get(),
		pending
	);
	pending.wait();

	// Whoever supplies the storage keeps the means to write it.
	auto *data = static_cast<float32_t*>(storage->get_host_ptr());
	for (std::size_t i = 0; i < 8; ++i)
	{
		data[i] = static_cast<float32_t>(i);
	}
	const array value(storage, descriptor);

	auto expected = doubles_of(read_elements(value));
	CHECK( twice(value) == expected );
	CHECK( get_transformation_count() == 1 );

	data[0] = 100.0F;
	expected[0] = 200.0F;
	CHECK( twice(value) == expected );
	CHECK( get_transformation_count() == 2 );
}

TEST_CASE_METHOD(
	kept_input_fixture,
	"Two operations share what one of them made of an input",
	"[content_stamp][cpu]"
)
{
	const auto value = make_sequence(8);
	const auto elements = read_elements(value);

	CHECK( twice(value) == doubles_of(elements) );
	CHECK( twice_plus_one(value) == doubles_of(elements, 1.0F) );
	CHECK( twice(value) == doubles_of(elements) );

	CHECK( get_transformation_count() == 1 );
}

TEST_CASE_METHOD(
	kept_input_fixture,
	"Two inputs that take turns are transformed at every turn",
	"[content_stamp][cpu]"
)
{
	// The programs keep the doubles of one input.
	const auto first = make_sequence(8);
	const auto second = make_sequence(8, 100.0F);
	const auto first_doubles = doubles_of(read_elements(first));
	const auto second_doubles = doubles_of(read_elements(second));

	CHECK( twice(first) == first_doubles );
	CHECK( twice(second) == second_doubles );
	CHECK( twice(first) == first_doubles );
	CHECK( twice(second) == second_doubles );

	CHECK( get_transformation_count() == 4 );
}

TEST_CASE_METHOD(
	kept_input_fixture,
	"A transformation that fails leaves nothing kept",
	"[content_stamp][cpu]"
)
{
	const auto first = make_sequence(8);
	const auto second = make_sequence(8, 100.0F);
	const auto first_doubles = doubles_of(read_elements(first));
	REQUIRE( twice(first) == first_doubles );
	REQUIRE( get_transformation_count() == 1 );

	// Half of the doubles of the first input are overwritten.
	record->fail_next = true;
	CHECK_THROWS_AS( twice(second), std::runtime_error );
	CHECK( get_transformation_count() == 2 );

	// The first input holds what it held, and is transformed again.
	CHECK( twice(first) == first_doubles );
	CHECK( get_transformation_count() == 3 );
}

TEST_CASE_METHOD(
	kept_input_fixture,
	"Launches from several threads share one transformation",
	"[content_stamp][cpu]"
)
{
	const std::size_t thread_count = 4;
	static const std::size_t launch_count = 64;

	const auto value = make_sequence(64).share_const();
	const auto expected = doubles_of(read_elements(value));
	REQUIRE( twice(value) == expected );
	REQUIRE( get_transformation_count() == 1 );

	// Allocated here, so that the threads do nothing but launch.
	std::vector<array> outputs;
	for (std::size_t i = 0; i < thread_count; ++i)
	{
		outputs.push_back(
			empty(
				make_descriptor({ 64 }),
				memory_resource_affinity::host,
				context
			)
		);
	}

	std::atomic<std::size_t> mismatch_count(0);
	std::vector<std::thread> threads;
	for (std::size_t i = 0; i < thread_count; ++i)
	{
		auto &output = outputs[i];
		threads.emplace_back(
			[this, &value, &expected, &output, &mismatch_count]
			{
				for (std::size_t j = 0; j < launch_count; ++j)
				{
					execute_unary(twice_operation(), value, context, &output);
					if (read_elements(output) != expected)
					{
						++mismatch_count;
					}
				}
			}
		);
	}
	for (auto &thread : threads)
	{
		thread.join();
	}

	CHECK( mismatch_count == 0 );
	CHECK( get_transformation_count() == 1 );
}
