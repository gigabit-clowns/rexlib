// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/libraries/eigen/gemm/eigen_gemm_product.hpp>

#include <backends/cpu/loops/layouts/operand_core.hpp>
#include <backends/cpu/skeletons/matrix_product/matrix_product_conjugation.hpp>

#include <complex>
#include <cstddef>
#include <vector>

using namespace rexlib::cpu;

namespace
{

operand_core row_major_core(std::size_t rows, std::size_t columns)
{
	return operand_core(
		2,
		{{ rows, columns }},
		{{ static_cast<std::ptrdiff_t>(columns), 1 }}
	);
}

} // anonymous namespace

TEST_CASE(
	"eigen_gemm_product should multiply the matrices it is handed, over "
	"the cores it was prepared for",
	"[eigen_gemm_product]"
)
{
	const eigen_gemm_product<double> product(
		row_major_core(2, 2),
		row_major_core(2, 3),
		row_major_core(3, 2),
		matrix_product_conjugation::none
	);
	const std::vector<double> right = { 1, 0, 0, 1, 1, 1 };

	// The same product computes any operands of those cores.
	const std::vector<double> first = { 1, 2, 3, 4, 5, 6 };
	const std::vector<double> second = { 6, 5, 4, 3, 2, 1 };
	std::vector<double> out(4, -1.0);

	product(out.data(), first.data(), right.data());
	CHECK( out == std::vector<double>{ 4, 5, 10, 11 } );

	product(out.data(), second.data(), right.data());
	CHECK( out == std::vector<double>{ 10, 9, 4, 3 } );
}

TEST_CASE(
	"eigen_gemm_product should conjugate the left operand when prepared to",
	"[eigen_gemm_product]"
)
{
	using complex_type = std::complex<double>;

	const eigen_gemm_product<complex_type> product(
		row_major_core(1, 2),
		row_major_core(1, 2),
		row_major_core(2, 2),
		matrix_product_conjugation::left
	);
	const std::vector<complex_type> left = { { 3, 4 }, { 1, -2 } };
	const std::vector<complex_type> identity = { 1, 0, 0, 1 };
	std::vector<complex_type> out(2);

	product(out.data(), left.data(), identity.data());

	CHECK( out == std::vector<complex_type>{ { 3, -4 }, { 1, 2 } } );
}
