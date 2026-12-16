// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/libraries/eigen/gemm/resolve_eigen_gemm.hpp>

#include <backends/cpu/skeletons/matrix_product/matrix_product_conjugation.hpp>

#include <core/layout/operand_core.hpp>

#include <complex>
#include <cstddef>
#include <cstdint>
#include <vector>

using namespace rexlib;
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

operand_core column_major_core(std::size_t rows, std::size_t columns)
{
	return operand_core(
		2,
		{{ rows, columns }},
		{{ 1, static_cast<std::ptrdiff_t>(rows) }}
	);
}

// Resolve the product of three cores and compute it.
template <typename T>
std::vector<T> multiply(
	const operand_core &out_core,
	const operand_core &left_core,
	const operand_core &right_core,
	const std::vector<T> &left,
	const std::vector<T> &right,
	matrix_product_conjugation conjugation = matrix_product_conjugation::none
)
{
	const auto product =
		resolve_eigen_gemm<T>(out_core, left_core, right_core, conjugation);
	REQUIRE( product != nullptr );

	std::vector<T> out(out_core.get_extent(0) * out_core.get_extent(1));
	product(
		out.data(),
		left.data(),
		right.data(),
		out_core,
		left_core,
		right_core
	);
	return out;
}

} // anonymous namespace

TEST_CASE(
	"resolve_eigen_gemm should multiply row-major matrices of small extents",
	"[resolve_eigen_gemm]"
)
{
	// A 2 by 3 matrix times a 3 by 4 one.
	const std::vector<float> left = { 1, 2, 3, 4, 5, 6 };
	const std::vector<float> right = {
		1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12
	};

	const auto out = multiply(
		row_major_core(2, 4),
		row_major_core(2, 3),
		row_major_core(3, 4),
		left,
		right
	);

	const std::vector<float> expected = { 38, 44, 50, 56, 83, 98, 113, 128 };
	CHECK( out == expected );
}

TEST_CASE(
	"resolve_eigen_gemm should multiply matrices with an extent above four",
	"[resolve_eigen_gemm]"
)
{
	// A 5 by 3 matrix times the 3 by 2 one that selects its first two
	// columns.
	const std::vector<float> left = {
		1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15
	};
	const std::vector<float> right = { 1, 0, 0, 1, 0, 0 };

	const auto out = multiply(
		row_major_core(5, 2),
		row_major_core(5, 3),
		row_major_core(3, 2),
		left,
		right
	);

	const std::vector<float> expected = {
		1, 2, 4, 5, 7, 8, 10, 11, 13, 14
	};
	CHECK( out == expected );
}

TEST_CASE(
	"resolve_eigen_gemm should multiply an operand that is not row-major",
	"[resolve_eigen_gemm]"
)
{
	// The right operand holds the values of the first case column by
	// column.
	const std::vector<float> left = { 1, 2, 3, 4, 5, 6 };
	const std::vector<float> right = {
		1, 5, 9, 2, 6, 10, 3, 7, 11, 4, 8, 12
	};

	const auto out = multiply(
		row_major_core(2, 4),
		row_major_core(2, 3),
		column_major_core(3, 4),
		left,
		right
	);

	const std::vector<float> expected = { 38, 44, 50, 56, 83, 98, 113, 128 };
	CHECK( out == expected );
}

TEST_CASE(
	"resolve_eigen_gemm should multiply a matrix by a column and a row by "
	"a matrix",
	"[resolve_eigen_gemm]"
)
{
	const operand_core pair(1, {{ 2, 0 }}, {{ 1, 0 }});
	const operand_core triple(1, {{ 3, 0 }}, {{ 1, 0 }});
	const std::vector<std::uint32_t> matrix = { 1, 2, 3, 4, 5, 6 };

	SECTION( "a 3 by 2 matrix by a column" )
	{
		const std::vector<std::uint32_t> column = { 10, 20 };

		const auto out = multiply(
			pad_as_column(triple),
			row_major_core(3, 2),
			pad_as_column(pair),
			matrix,
			column
		);

		CHECK( out == std::vector<std::uint32_t>{ 50, 110, 170 } );
	}

	SECTION( "a row by a 2 by 3 matrix" )
	{
		const std::vector<std::uint32_t> row = { 1, 2 };

		const auto out = multiply(
			pad_as_row(triple),
			pad_as_row(pair),
			row_major_core(2, 3),
			row,
			matrix,
			matrix_product_conjugation::left
		);

		CHECK( out == std::vector<std::uint32_t>{ 9, 12, 15 } );
	}
}

TEST_CASE(
	"resolve_eigen_gemm should conjugate the left operand only when asked",
	"[resolve_eigen_gemm]"
)
{
	using complex_type = std::complex<float>;

	// The right operand is the identity, so the product is the left
	// operand, conjugated or not.
	const std::vector<complex_type> left = {
		{ 3, 4 }, { 1, -2 }, { 5, 1 }, { 2, -3 }
	};
	const std::vector<complex_type> conjugated = {
		{ 3, -4 }, { 1, 2 }, { 5, -1 }, { 2, 3 }
	};
	const std::vector<complex_type> identity = { 1, 0, 0, 1 };

	SECTION( "row-major operands" )
	{
		CHECK(
			multiply(
				row_major_core(2, 2),
				row_major_core(2, 2),
				row_major_core(2, 2),
				left,
				identity
			) == left
		);
		CHECK(
			multiply(
				row_major_core(2, 2),
				row_major_core(2, 2),
				row_major_core(2, 2),
				left,
				identity,
				matrix_product_conjugation::left
			) == conjugated
		);
	}

	SECTION( "an output that is not row-major" )
	{
		// The output is written column by column.
		const std::vector<complex_type> transposed = {
			{ 3, -4 }, { 5, -1 }, { 1, 2 }, { 2, 3 }
		};

		CHECK(
			multiply(
				column_major_core(2, 2),
				row_major_core(2, 2),
				row_major_core(2, 2),
				left,
				identity,
				matrix_product_conjugation::left
			) == transposed
		);
	}

	SECTION( "a row on the left" )
	{
		const operand_core pair(1, {{ 2, 0 }}, {{ 1, 0 }});
		const std::vector<complex_type> row = { { 3, 4 }, { 1, -2 } };

		CHECK(
			multiply(
				pad_as_row(pair),
				pad_as_row(pair),
				row_major_core(2, 2),
				row,
				identity,
				matrix_product_conjugation::left
			) == std::vector<complex_type>{ { 3, -4 }, { 1, 2 } }
		);
	}
}
