// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/em/skeletons/central_slice/unit_transfer_table.hpp>

#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;

TEST_CASE(
	"unit_transfer_table should hold a 1 for every sample of a half spectrum",
	"[unit_transfer_table]"
)
{
	const unit_transfer_table<float> even(6);
	const unit_transfer_table<double> odd(3);

	CHECK(
		std::vector<float>(even.get_image(), even.get_image() + 24) ==
		std::vector<float>(24, 1.0F)
	);
	CHECK(
		std::vector<double>(odd.get_image(), odd.get_image() + 6) ==
		std::vector<double>(6, 1.0)
	);
}
