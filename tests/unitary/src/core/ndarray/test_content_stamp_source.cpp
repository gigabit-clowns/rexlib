// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <core/ndarray/content_stamp_source.hpp>

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/hardware/content_stamp.hpp>

#include <cstddef>
#include <thread>
#include <vector>

using namespace rexlib;

namespace
{

// A stamp has no comparison of its own: two of them are compared as the
// stamps of one operand.
bool match(content_stamp first, content_stamp second)
{
	operand_descriptor current;
	current.set_content_stamp(first);
	operand_descriptor previous;
	previous.set_content_stamp(second);
	return current.has_contents_of(previous);
}

} // anonymous namespace

TEST_CASE(
	"content_stamp_source of memory that others may write should give no "
	"known contents",
	"[content_stamp_source]"
)
{
	content_stamp_source source(false);

	CHECK_FALSE( match(source.get(), source.get()) );

	source.renew();
	CHECK_FALSE( match(source.get(), source.get()) );
}

TEST_CASE(
	"content_stamp_source should give the same stamp until it is renewed",
	"[content_stamp_source]"
)
{
	content_stamp_source source(true);

	const auto first = source.get();
	CHECK( match(source.get(), first) );

	source.renew();
	const auto second = source.get();
	CHECK_FALSE( match(second, first) );
	CHECK( match(source.get(), second) );
}

TEST_CASE(
	"content_stamp_source should never give the stamp of another source",
	"[content_stamp_source]"
)
{
	content_stamp_source first(true);
	content_stamp_source second(true);

	std::vector<content_stamp> given;
	for (std::size_t i = 0; i < 8; ++i)
	{
		given.push_back(first.get());
		given.push_back(second.get());
		first.renew();
		second.renew();
	}

	for (std::size_t i = 0; i < given.size(); ++i)
	{
		for (std::size_t j = 0; j < given.size(); ++j)
		{
			CHECK( match(given[i], given[j]) == (i == j) );
		}
	}
}

TEST_CASE(
	"content_stamp_source should give no known contents once revoked",
	"[content_stamp_source]"
)
{
	content_stamp_source source(true);
	const auto before = source.get();

	source.revoke();
	CHECK_FALSE( match(source.get(), before) );
	CHECK_FALSE( match(source.get(), source.get()) );

	source.renew();
	CHECK_FALSE( match(source.get(), source.get()) );
}

TEST_CASE(
	"content_stamp_source should stay revoked whatever is renewed at the "
	"same time",
	"[content_stamp_source]"
)
{
	for (std::size_t attempt = 0; attempt < 64; ++attempt)
	{
		content_stamp_source source(true);

		std::vector<std::thread> writers;
		for (std::size_t i = 0; i < 4; ++i)
		{
			writers.emplace_back(
				[&source]
				{
					for (std::size_t j = 0; j < 256; ++j)
					{
						source.renew();
					}
				}
			);
		}
		source.revoke();
		for (auto &writer : writers)
		{
			writer.join();
		}

		CHECK_FALSE( match(source.get(), source.get()) );
	}
}
