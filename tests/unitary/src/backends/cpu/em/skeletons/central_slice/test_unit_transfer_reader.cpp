// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/em/skeletons/central_slice/unit_transfer_reader.hpp>

using namespace rexlib;
using namespace rexlib::cpu;

TEST_CASE(
	"unit_transfer_reader should read the image of its table",
	"[unit_transfer_reader]"
)
{
	const unit_transfer_table<float> table(6);
	const unit_transfer_reader<float> reader(table);

	CHECK( reader.read() == table.get_image() );
}
