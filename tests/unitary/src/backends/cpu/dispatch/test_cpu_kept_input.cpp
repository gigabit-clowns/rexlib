// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/cpu/hardware/cpu_command_queue.hpp>
#include <core/dispatch/launch.hpp>
#include <core/hardware/host_memory/host_buffer.hpp>

#include <rexlib/backends/cpu/hardware/cpu_program.hpp>
#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/hardware/content_stamp.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/ndarray/const_array_ref.hpp>
#include <rexlib/core/numerical/fixed_width_float.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>

#include "../hardware/mock/serial_pool.hpp"
#include "../../../core/dispatch/fixtures/launch_fixture.hpp"

#include <cstddef>
#include <memory>
#include <mutex>
#include <vector>

// A program that is built once and launched many times on the queue of the
// CPU, as a pipeline of programs does. It transforms its input before it
// uses it and keeps in itself what it made, for as long as the command says
// that the input holds the same contents.

using namespace rexlib;

namespace
{

// The double of every element of an input, with the input it was made from.
struct kept_doubles
{
	std::mutex mutex;
	operand_descriptor source;
	std::vector<float32_t> values;
	std::size_t transformation_count = 0;
};

// result = 2 * value, over contiguous float32.
class doubling_program final
	: public cpu::cpu_program
{
public:
	doubling_program(operand_descriptor input, std::size_t count)
		: m_input(std::move(input))
		, m_count(count)
		, m_kept(std::make_shared<kept_doubles>())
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

		const std::lock_guard<std::mutex> lock(m_kept->mutex);
		if (!input.has_contents_of(m_kept->source))
		{
			m_kept->source = operand_descriptor();
			++m_kept->transformation_count;
			m_kept->values.resize(m_count);
			for (std::size_t i = 0; i < m_count; ++i)
			{
				m_kept->values[i] = 2 * source[i];
			}
			m_kept->source = input;
		}

		for (std::size_t i = 0; i < m_count; ++i)
		{
			destination[i] = m_kept->values[i];
		}
	}

	std::size_t get_transformation_count() const
	{
		const std::lock_guard<std::mutex> lock(m_kept->mutex);
		return m_kept->transformation_count;
	}

private:
	operand_descriptor m_input;
	std::size_t m_count;
	std::shared_ptr<kept_doubles> m_kept;
};

// result = value, over contiguous float32: a command that writes an array.
class filling_program final
	: public cpu::cpu_program
{
public:
	filling_program(float32_t value, std::size_t count)
		: m_value(value)
		, m_count(count)
	{
	}

	void execute(
		span<const std::shared_ptr<buffer>> outputs,
		span<const std::shared_ptr<const buffer>> /*inputs*/,
		span<const content_stamp> /*input_stamps*/,
		span<const std::shared_ptr<buffer>> /*scratch*/,
		cpu::thread_pool & /*pool*/
	) const override
	{
		auto *destination =
			static_cast<float32_t*>(outputs[0]->get_host_ptr());
		for (std::size_t i = 0; i < m_count; ++i)
		{
			destination[i] = m_value;
		}
	}

private:
	float32_t m_value;
	std::size_t m_count;
};

class built_once_fixture
	: public test::launch_fixture
{
public:
	built_once_fixture()
		: test::launch_fixture(
			std::make_shared<cpu::cpu_command_queue>(cpu::get_serial_pool())
		)
	{
	}

protected:
	static constexpr std::size_t count = 8;

	static std::shared_ptr<buffer> make_storage()
	{
		return std::make_shared<host_buffer>(
			count * sizeof(float32_t),
			alignof(float32_t)
		);
	}

	// An array the library allocated, so that its contents are known.
	static array make_allocated()
	{
		return make_allocated_array(make_storage(), make_descriptor({ count }));
	}

	// Build the program once, for the layout of an input.
	static std::shared_ptr<const doubling_program> build(const array &input)
	{
		return std::make_shared<const doubling_program>(
			operand_descriptor::from_array(input),
			count
		);
	}

	// Write a value all over an array, through a command.
	void fill(const array &target, float32_t value)
	{
		launch(
			std::make_shared<const filling_program>(value, count),
			make_span(&target, 1),
			span<const const_array_ref>(),
			context
		);
	}

	// Launch a program on an input and return the first element it wrote,
	// which every other element equals.
	float32_t run(
		const std::shared_ptr<const doubling_program> &program,
		const_array_ref input
	)
	{
		const auto output = make_allocated();
		launch(program, make_span(&output, 1), make_span(&input, 1), context);

		const auto *data =
			static_cast<const float32_t*>(output.get_storage()->get_host_ptr());
		for (std::size_t i = 1; i < count; ++i)
		{
			REQUIRE( data[i] == data[0] );
		}
		return data[0];
	}
};

constexpr std::size_t built_once_fixture::count;

} // anonymous namespace

TEST_CASE_METHOD(
	built_once_fixture,
	"A program built once transforms its input once over many launches",
	"[content_stamp][cpu][launch]"
)
{
	const auto volume = make_allocated();
	fill(volume, 3);
	const auto program = build(volume);

	for (int i = 0; i < 5; ++i)
	{
		CHECK( run(program, volume) == 6 );
	}

	CHECK( program->get_transformation_count() == 1 );
}

TEST_CASE_METHOD(
	built_once_fixture,
	"A program built once transforms its input again after a command "
	"writes it",
	"[content_stamp][cpu][launch]"
)
{
	const auto volume = make_allocated();
	fill(volume, 3);
	const auto program = build(volume);

	CHECK( run(program, volume) == 6 );
	CHECK( run(program, volume) == 6 );
	REQUIRE( program->get_transformation_count() == 1 );

	fill(volume, 5);

	CHECK( run(program, volume) == 10 );
	CHECK( run(program, volume) == 10 );
	CHECK( program->get_transformation_count() == 2 );
}

TEST_CASE_METHOD(
	built_once_fixture,
	"A program built once tells apart the arrays it is launched on",
	"[content_stamp][cpu][launch]"
)
{
	const auto first = make_allocated();
	const auto second = make_allocated();
	fill(first, 3);
	fill(second, 4);
	const auto program = build(first);

	CHECK( run(program, first) == 6 );
	CHECK( run(program, second) == 8 );
	CHECK( run(program, second) == 8 );
	CHECK( run(program, first) == 6 );

	// One form is kept, so each change of array makes it again.
	CHECK( program->get_transformation_count() == 3 );
}

TEST_CASE_METHOD(
	built_once_fixture,
	"A program built once keeps nothing of an input over storage that was "
	"supplied",
	"[content_stamp][cpu][launch]"
)
{
	const array supplied(make_storage(), make_descriptor({ count }));
	fill(supplied, 3);
	const auto program = build(supplied);

	CHECK( run(program, supplied) == 6 );
	CHECK( run(program, supplied) == 6 );

	CHECK( program->get_transformation_count() == 2 );
}
