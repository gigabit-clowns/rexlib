// SPDX-License-Identifier: GPL-3.0-only

#pragma once

/**
 * @file
 * @brief The definition of resolve_eigen_gemm.
 *
 * Only the eigen_gemm_<type>.cpp translation units include this header.
 * Everything else includes resolve_eigen_gemm.hpp, which declares the
 * function without naming Eigen.
 *
 * The explicit instantiations are spread over several translation units
 * because an element type on the fixed-size grid names 5x5x5 distinct
 * (M, K, N) shapes, each a separate instantiation of Eigen's product
 * expression templates. All such types in one translation unit peaked near
 * ten gigabytes, which is more than a CI runner has. A type per translation
 * unit keeps each under two and a half, and costs nothing at run time: the
 * grid is walked once per program and collapses to a stored function
 * pointer.
 *
 * @see REXLIB_INSTANTIATE_EIGEN_GEMM
 */

#include <backends/cpu/libraries/eigen/gemm/dispatch_extent.hpp>
#include <backends/cpu/libraries/eigen/gemm/eigen_gemm_scalar.hpp>
#include <backends/cpu/libraries/eigen/gemm/resolve_eigen_gemm.hpp>
#include <backends/cpu/loops/layouts/core_layout_kind.hpp>

#include <Eigen/Dense>

#include <complex>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace Eigen
{

/// wrapping_uint16 as an unsigned integer of 16 bits.
template <>
struct NumTraits<rexlib::cpu::wrapping_uint16>
	: GenericNumTraits<std::uint16_t>
{
	using Real = rexlib::cpu::wrapping_uint16;
	using NonInteger = rexlib::cpu::wrapping_uint16;
	using Nested = rexlib::cpu::wrapping_uint16;
	using Literal = rexlib::cpu::wrapping_uint16;

	// NOLINTBEGIN(cppcoreguidelines-use-enum-class)
	// NOLINTBEGIN(readability-identifier-naming)
	enum
	{
		IsComplex = 0,
		IsInteger = 1,
		IsSigned = 0,
		RequireInitialization = 0,
		ReadCost = 1,
		AddCost = 1,
		MulCost = 1
	};
	// NOLINTEND(readability-identifier-naming)
	// NOLINTEND(cppcoreguidelines-use-enum-class)
};

} // namespace Eigen

namespace rexlib
{
namespace cpu
{
namespace detail
{

/**
 * @brief The storage option a (Rows, Cols) Eigen::Matrix may take, some of
 * which may be Eigen::Dynamic.
 *
 * Eigen requires, rather than merely allows, a specific option on a matrix
 * that is really a vector: a row vector (Rows == 1, Cols > 1, including
 * Cols == Eigen::Dynamic) must have the RowMajor bit set, and a column
 * vector (Cols == 1, Rows > 1 or Dynamic) must not. Getting this backwards,
 * or leaving it at the caller's general-matrix choice, fails
 * INVALID_MATRIX_TEMPLATE_PARAMETERS.
 *
 * A 1x1 matrix is both at once, so neither constraint actually applies to
 * it; it is kept at the default (0) explicitly rather than falling through
 * to the general-matrix branch.
 */
template <int Rows, int Cols, bool RowMajor>
struct eigen_matrix_options
	: std::integral_constant<
		int,
		RowMajor
			? static_cast<int>(Eigen::RowMajor)
			: static_cast<int>(Eigen::ColMajor)
	>
{
};

template <int Cols, bool RowMajor>
struct eigen_matrix_options<1, Cols, RowMajor>
	: std::integral_constant<int, static_cast<int>(Eigen::RowMajor)>
{
};

template <int Rows, bool RowMajor>
struct eigen_matrix_options<Rows, 1, RowMajor>
	: std::integral_constant<int, 0>
{
};

template <bool RowMajor>
struct eigen_matrix_options<1, 1, RowMajor>
	: std::integral_constant<int, 0>
{
};

/**
 * @brief Pass a matrix expression through unchanged, or lazily conjugated.
 *
 * The tag mirrors dispatch_extent's visitors: which overload runs is
 * chosen once at compile time by the caller's ConjugateLeft template
 * argument, rather than by a runtime branch that would have to give both
 * branches one common type.
 */
template <typename Derived>
inline
const Derived& maybe_conjugate_left(
	const Eigen::MatrixBase<Derived> &m, std::false_type
) noexcept
{
	return m.derived();
}

template <typename Derived>
inline
auto maybe_conjugate_left(
	const Eigen::MatrixBase<Derived> &m, std::true_type
)
{
	return m.derived().conjugate();
}

/**
 * @brief GEMM over row-major-contiguous operands, with a (M, K, N) shape
 * that may be fully fixed, fully dynamic, or any mix of the two.
 *
 * Every one of M, K and N is independently either a small literal or
 * Eigen::Dynamic; Eigen::Map's (pointer, rows, cols) constructor accepts
 * either uniformly (a no-op check against the operand_core's own extents
 * when a dimension is fixed, the only way to know the size at all when it
 * is not), so this one function serves what used to be two: a fully fixed
 * small matrix is exactly as unrolled as it always was, since the compiler
 * still sees Rows/ColsAtCompileTime as literals regardless of which
 * constructor built the Map, and a batch of, say, many points (a large,
 * dynamic M) times one small fixed matrix (K, N) now keeps the small
 * dimensions unrolled instead of falling back to a fully dynamic product
 * merely because one dimension did not fit the old fixed path's range.
 *
 * Callers are what guarantee the M, K, N named here match the operands'
 * actual extents when they are literals: nothing here re-checks that.
 *
 * @tparam ConjugateLeft Whether the left operand is conjugated before the
 * product. Defaults to false.
 */
template <
	int M, int K, int N, bool RowMajor, typename T, bool ConjugateLeft = false
>
void gemm_call_contiguous(
	T *out,
	const T *left,
	const T *right,
	const operand_core &out_core,
	const operand_core &left_core,
	const operand_core &right_core
)
{
	using left_matrix =
		Eigen::Matrix<T, M, K, eigen_matrix_options<M, K, RowMajor>::value>;
	using right_matrix =
		Eigen::Matrix<T, K, N, eigen_matrix_options<K, N, RowMajor>::value>;
	using out_matrix =
		Eigen::Matrix<T, M, N, eigen_matrix_options<M, N, RowMajor>::value>;

	const Eigen::Map<const left_matrix> left_map(
		left,
		static_cast<Eigen::Index>(left_core.get_extent(0)),
		static_cast<Eigen::Index>(left_core.get_extent(1))
	);
	const Eigen::Map<const right_matrix> right_map(
		right,
		static_cast<Eigen::Index>(right_core.get_extent(0)),
		static_cast<Eigen::Index>(right_core.get_extent(1))
	);
	Eigen::Map<out_matrix> out_map(
		out,
		static_cast<Eigen::Index>(out_core.get_extent(0)),
		static_cast<Eigen::Index>(out_core.get_extent(1))
	);
	out_map.noalias() = maybe_conjugate_left(
		left_map, std::integral_constant<bool, ConjugateLeft>{}
	) * right_map;
}

/**
 * @brief GEMM over operands of arbitrary, runtime-known strides.
 *
 * The one fallback an operand not contiguous of the major order
 * gemm_call_contiguous assumes uses; always fully dynamic, since there is
 * no fixed shape worth unrolling for a stride pattern the caller cannot
 * even guarantee is packed.
 *
 * @tparam ConjugateLeft See gemm_call_contiguous's parameter of the same
 * name.
 */
template <typename T, bool ConjugateLeft = false>
void gemm_call_strided(
	T *out,
	const T *left,
	const T *right,
	const operand_core &out_core,
	const operand_core &left_core,
	const operand_core &right_core
)
{
	using dynamic_matrix = Eigen::Matrix<T, Eigen::Dynamic, Eigen::Dynamic>;
	using stride_t = Eigen::Stride<Eigen::Dynamic, Eigen::Dynamic>;

	const Eigen::Map<const dynamic_matrix, 0, stride_t> left_map(
		left,
		static_cast<Eigen::Index>(left_core.get_extent(0)),
		static_cast<Eigen::Index>(left_core.get_extent(1)),
		stride_t(left_core.get_stride(1), left_core.get_stride(0))
	);
	const Eigen::Map<const dynamic_matrix, 0, stride_t> right_map(
		right,
		static_cast<Eigen::Index>(right_core.get_extent(0)),
		static_cast<Eigen::Index>(right_core.get_extent(1)),
		stride_t(right_core.get_stride(1), right_core.get_stride(0))
	);
	Eigen::Map<dynamic_matrix, 0, stride_t> out_map(
		out,
		static_cast<Eigen::Index>(out_core.get_extent(0)),
		static_cast<Eigen::Index>(out_core.get_extent(1)),
		stride_t(out_core.get_stride(1), out_core.get_stride(0))
	);
	out_map.noalias() = maybe_conjugate_left(
		left_map, std::integral_constant<bool, ConjugateLeft>{}
	) * right_map;
}

/**
 * @brief Types worth instantiating the fixed-size dispatch grid for.
 *
 * is_eigen_scalar decides what this backend executes at all; this is
 * the separate, narrower question of what is worth the compile time cost of
 * naming small extents as literals individually. Every other supported type
 * still executes correctly and still keeps whichever operands are
 * contiguous free of a runtime stride, through
 * gemm_call_contiguous<Dynamic, Dynamic, Dynamic, ...> alone, just without
 * any dimension named as a literal.
 *
 * The real types alone are on the grid. A complex scalar costs about the
 * same to compile as a real one and, being four real multiplies per
 * element, gains proportionally less from having its extents unrolled;
 * together the two of them were the larger half of a grid that no CI
 * runner could compile four translation units of at once. The small fixed
 * shapes this exists for, the 3x3 and 4x4 of a rotation or a homogeneous
 * transform, are real in every case this codebase has.
 */
template <typename T>
struct eigen_fixed_path_support
	: std::integral_constant<
		bool,
		std::is_same<T, float>::value ||
		std::is_same<T, double>::value
	>
{
};

/**
 * @brief Whether the three operands of a product can be read as contiguous
 * row-major matrices.
 *
 * It decides between gemm_call_contiguous and gemm_call_strided. Only
 * row-major is given the contiguous path, since the layouts of this
 * codebase default to it. A column-major operand is still multiplied
 * correctly, through the strided path, which halves the grid below for a
 * case this backend does not expect to be common.
 */
inline bool are_row_major_compatible(
	const operand_core &out_core,
	const operand_core &left_core,
	const operand_core &right_core
) noexcept
{
	return
		is_row_major_compatible(classify_core_layout(out_core)) &&
		is_row_major_compatible(classify_core_layout(left_core)) &&
		is_row_major_compatible(classify_core_layout(right_core));
}


/**
 * @brief Pick the N instantiation of gemm_call_contiguous for an M and a K
 * already known.
 *
 * M and K are this class template's own parameters, already concrete by the
 * time gemm_call_contiguous is named below: nothing here is derived through
 * decltype from a generic lambda's deduced argument, unlike an earlier
 * version of this dispatch, which some MSVC toolsets fail to compile (a
 * class template instantiation failure reached however M was carried,
 * fixed size or not, real or complex scalar) even though the exact same
 * instantiation compiles when named directly, as it is here.
 *
 * The two overloads are dispatch_extent's two possible calls for N: a
 * literal names itself, and a still-runtime size (past what is worth
 * naming, see eigen_fixed_path_support and dispatch_extent) names N
 * Eigen::Dynamic instead of clamping to the largest literal, which is what
 * lets M and K stay unrolled even when this one is large.
 */
template <int M, int K, typename T>
struct select_gemm_n_visitor
{
	template <int N>
	eigen_gemm_function_type<T> operator()(
		std::integral_constant<int, N>
	) const noexcept
	{
		return &gemm_call_contiguous<M, K, N, true, T>;
	}

	eigen_gemm_function_type<T> operator()(std::size_t) const noexcept
	{
		return &gemm_call_contiguous<M, K, Eigen::Dynamic, true, T>;
	}
};

template <int M, int K, typename T>
eigen_gemm_function_type<T> select_gemm_n(std::size_t n) noexcept
{
	return dispatch_extent(n, select_gemm_n_visitor<M, K, T>{});
}

/**
 * @brief Pick the K instantiation of select_gemm_n for an M already known.
 *
 * @see select_gemm_n_visitor
 */
template <int M, typename T>
class select_gemm_kn_visitor
{
public:
	explicit select_gemm_kn_visitor(std::size_t n) noexcept
		: m_n(n)
	{
	}

	template <int K>
	eigen_gemm_function_type<T> operator()(
		std::integral_constant<int, K>
	) const noexcept
	{
		return select_gemm_n<M, K, T>(m_n);
	}

	eigen_gemm_function_type<T> operator()(std::size_t) const noexcept
	{
		return select_gemm_n<M, Eigen::Dynamic, T>(m_n);
	}

private:
	std::size_t m_n;
};

template <int M, typename T>
eigen_gemm_function_type<T> select_gemm_kn(
	std::size_t k,
	std::size_t n
) noexcept
{
	return dispatch_extent(k, select_gemm_kn_visitor<M, T>(n));
}

/**
 * @brief Pick the M instantiation of select_gemm_kn.
 *
 * @see select_gemm_n_visitor
 */
template <typename T>
class select_gemm_mkn_visitor
{
public:
	explicit select_gemm_mkn_visitor(std::size_t k, std::size_t n) noexcept
		: m_k(k)
		, m_n(n)
	{
	}

	template <int M>
	eigen_gemm_function_type<T> operator()(
		std::integral_constant<int, M>
	) const noexcept
	{
		return select_gemm_kn<M, T>(m_k, m_n);
	}

	eigen_gemm_function_type<T> operator()(std::size_t) const noexcept
	{
		return select_gemm_kn<Eigen::Dynamic, T>(m_k, m_n);
	}

private:
	std::size_t m_k;
	std::size_t m_n;
};

template <typename T>
eigen_gemm_function_type<T> select_gemm_mkn(
	std::size_t m,
	std::size_t k,
	std::size_t n
) noexcept
{
	return dispatch_extent(m, select_gemm_mkn_visitor<T>(k, n));
}

/**
 * @brief Whether conjugating an operand of an element type changes it.
 */
template <typename T>
struct eigen_conjugation_support
	: std::false_type
{
};

template <typename T>
struct eigen_conjugation_support<std::complex<T>>
	: std::true_type
{
};

/**
 * @brief Pick the product of an element type off the fixed-size grid.
 *
 * No extent is named as a literal, except the one a vector operand has:
 * a product whose output is a column, or whose left operand is a row, is
 * told so, and Eigen multiplies it as a matrix by a vector.
 */
template <typename T, bool ConjugateLeft>
eigen_gemm_function_type<T> select_dynamic_gemm(
	std::size_t m,
	std::size_t n,
	bool contiguous
) noexcept
{
	if (!contiguous)
	{
		return &gemm_call_strided<T, ConjugateLeft>;
	}
	if (n == 1)
	{
		return &gemm_call_contiguous<
			Eigen::Dynamic, Eigen::Dynamic, 1, true, T, ConjugateLeft
		>;
	}
	if (m == 1)
	{
		return &gemm_call_contiguous<
			1, Eigen::Dynamic, Eigen::Dynamic, true, T, ConjugateLeft
		>;
	}
	return &gemm_call_contiguous<
		Eigen::Dynamic, Eigen::Dynamic, Eigen::Dynamic, true, T, ConjugateLeft
	>;
}

template <typename T>
eigen_gemm_function_type<T> resolve_dynamic_gemm(
	std::size_t m,
	std::size_t n,
	bool contiguous,
	matrix_product_conjugation conjugation,
	std::true_type /* eigen_conjugation_support<T> */
) noexcept
{
	if (conjugation == matrix_product_conjugation::left)
	{
		return select_dynamic_gemm<T, true>(m, n, contiguous);
	}
	return select_dynamic_gemm<T, false>(m, n, contiguous);
}

template <typename T>
eigen_gemm_function_type<T> resolve_dynamic_gemm(
	std::size_t m,
	std::size_t n,
	bool contiguous,
	matrix_product_conjugation /*conjugation*/,
	std::false_type /* eigen_conjugation_support<T> */
) noexcept
{
	return select_dynamic_gemm<T, false>(m, n, contiguous);
}

// The types on the grid are real, so a conjugation changes nothing.
template <typename T>
eigen_gemm_function_type<T> resolve_gemm(
	std::size_t m,
	std::size_t k,
	std::size_t n,
	bool contiguous,
	matrix_product_conjugation /*conjugation*/,
	std::true_type /* eigen_fixed_path_support<T> */
)
{
	static_assert(
		!eigen_conjugation_support<T>::value,
		"The fixed-size grid has no conjugated products."
	);

	if (contiguous)
	{
		return select_gemm_mkn<T>(m, k, n);
	}
	return &gemm_call_strided<T>;
}

template <typename T>
eigen_gemm_function_type<T> resolve_gemm(
	std::size_t m,
	std::size_t /*k*/,
	std::size_t n,
	bool contiguous,
	matrix_product_conjugation conjugation,
	std::false_type /* eigen_fixed_path_support<T> */
) noexcept
{
	return resolve_dynamic_gemm<T>(
		m,
		n,
		contiguous,
		conjugation,
		eigen_conjugation_support<T>{}
	);
}

} // namespace detail

template <typename T>
eigen_gemm_function_type<T> resolve_eigen_gemm(
	const operand_core &out_core,
	const operand_core &left_core,
	const operand_core &right_core,
	matrix_product_conjugation conjugation
)
{
	static_assert(
		std::is_same<typename eigen_gemm_scalar<T>::type, T>::value,
		"Eigen computes a product in the scalar eigen_gemm_scalar gives."
	);

	return detail::resolve_gemm<T>(
		left_core.get_extent(0),
		left_core.get_extent(1),
		right_core.get_extent(1),
		detail::are_row_major_compatible(out_core, left_core, right_core),
		conjugation,
		detail::eigen_fixed_path_support<T>{}
	);
}

} // namespace cpu
} // namespace rexlib

/**
 * @brief Instantiate resolve_eigen_gemm for one element type.
 *
 * @param T The element type, which must satisfy is_eigen_scalar.
 */
#define REXLIB_INSTANTIATE_EIGEN_GEMM(T)                                      \
	template eigen_gemm_function_type<T> resolve_eigen_gemm<T>(               \
		const operand_core&,                                                  \
		const operand_core&,                                                  \
		const operand_core&,                                                  \
		matrix_product_conjugation                                            \
	)
