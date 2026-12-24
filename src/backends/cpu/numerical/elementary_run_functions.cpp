// SPDX-License-Identifier: GPL-3.0-only

#include "elementary_run_functions.hpp"

#include <array>
#include <cmath>
#include <cstddef>
#include <limits>

// Highway includes this file again for each target.
#undef HWY_TARGET_INCLUDE
// NOLINTNEXTLINE(readability-identifier-naming)
#define HWY_TARGET_INCLUDE \
	"backends/cpu/numerical/elementary_run_functions.cpp"
#include <hwy/foreach_target.h>

#include <hwy/highway.h>
#include <hwy/contrib/math/math-inl.h>

HWY_BEFORE_NAMESPACE();
namespace rexlib
{
namespace cpu
{
namespace HWY_NAMESPACE
{

namespace
{

namespace hn = hwy::HWY_NAMESPACE;

/// Set every lane to a value given for each element type.
template <typename D>
HWY_INLINE hn::VFromD<D> set_by_type(D d, float single, double precise)
{
	using T = hn::TFromD<D>;
	return hn::Set(
		d,
		sizeof(T) == sizeof(float)
			? static_cast<T>(single)
			: static_cast<T>(precise)
	);
}

/// Set every lane to the largest finite value.
template <typename D>
HWY_INLINE hn::VFromD<D> set_largest(D d)
{
	return hn::Set(d, std::numeric_limits<hn::TFromD<D>>::max());
}

/// Set every lane to the smallest normal value.
template <typename D>
HWY_INLINE hn::VFromD<D> set_smallest_normal(D d)
{
	return hn::Set(d, std::numeric_limits<hn::TFromD<D>>::min());
}

/// Tell which lanes lie in [lower, upper]. A NaN does not.
template <typename D, typename V>
HWY_INLINE hn::MFromD<D> lies_within(D, V x, V lower, V upper)
{
	return hn::And(hn::Ge(x, lower), hn::Le(x, upper));
}

/// Tell which lanes are finite and below or at an upper bound.
template <typename D, typename V>
HWY_INLINE hn::MFromD<D> is_finite_up_to(D d, V x, V upper)
{
	return lies_within(d, x, hn::Neg(set_largest(d)), upper);
}

/// Tell which lanes are normal, of a magnitude below or at an upper bound.
template <typename D, typename V>
HWY_INLINE hn::MFromD<D> is_normal_up_to(D d, V x, V upper)
{
	return lies_within(d, hn::Abs(x), set_smallest_normal(d), upper);
}

// The functions. Each evaluates a vector, tells which lanes that is good for
// and evaluates one element otherwise, with the C library.

struct exp_function
{
	template <typename D, typename V>
	static HWY_INLINE hn::MFromD<D> admits(D d, V x)
	{
		return is_finite_up_to(d, x, set_by_type(d, 104.0F, 706.0));
	}

	template <typename D, typename V>
	static HWY_INLINE V evaluate(D d, V x)
	{
		return hn::Exp(d, x);
	}

	template <typename T>
	static HWY_INLINE T evaluate_element(T x)
	{
		return std::exp(x);
	}
};

struct exp2_function
{
	template <typename D, typename V>
	static HWY_INLINE hn::MFromD<D> admits(D d, V x)
	{
		return is_finite_up_to(d, x, set_by_type(d, 128.0F, 1024.0));
	}

	template <typename D, typename V>
	static HWY_INLINE V evaluate(D d, V x)
	{
		return hn::Exp2(d, x);
	}

	template <typename T>
	static HWY_INLINE T evaluate_element(T x)
	{
		return std::exp2(x);
	}
};

struct expm1_function
{
	template <typename D, typename V>
	static HWY_INLINE hn::MFromD<D> admits(D d, V x)
	{
		const auto bound = set_by_type(d, 104.0F, 706.0);
		return hn::And(
			is_finite_up_to(d, x, bound),
			hn::Ge(hn::Abs(x), set_smallest_normal(d))
		);
	}

	template <typename D, typename V>
	static HWY_INLINE V evaluate(D d, V x)
	{
		return hn::Expm1(d, x);
	}

	template <typename T>
	static HWY_INLINE T evaluate_element(T x)
	{
		return std::expm1(x);
	}
};

struct log_function
{
	template <typename D, typename V>
	static HWY_INLINE hn::MFromD<D> admits(D d, V x)
	{
		return lies_within(d, x, set_smallest_normal(d), set_largest(d));
	}

	template <typename D, typename V>
	static HWY_INLINE V evaluate(D d, V x)
	{
		return hn::Log(d, x);
	}

	template <typename T>
	static HWY_INLINE T evaluate_element(T x)
	{
		return std::log(x);
	}
};

struct log2_function
{
	template <typename D, typename V>
	static HWY_INLINE hn::MFromD<D> admits(D d, V x)
	{
		return lies_within(d, x, set_smallest_normal(d), set_largest(d));
	}

	template <typename D, typename V>
	static HWY_INLINE V evaluate(D d, V x)
	{
		return hn::Log2(d, x);
	}

	template <typename T>
	static HWY_INLINE T evaluate_element(T x)
	{
		return std::log2(x);
	}
};

struct log10_function
{
	template <typename D, typename V>
	static HWY_INLINE hn::MFromD<D> admits(D d, V x)
	{
		return lies_within(d, x, set_smallest_normal(d), set_largest(d));
	}

	template <typename D, typename V>
	static HWY_INLINE V evaluate(D d, V x)
	{
		return hn::Log10(d, x);
	}

	template <typename T>
	static HWY_INLINE T evaluate_element(T x)
	{
		return std::log10(x);
	}
};

struct log1p_function
{
	template <typename D, typename V>
	static HWY_INLINE hn::MFromD<D> admits(D d, V x)
	{
		return lies_within(d, x, set_smallest_normal(d), set_largest(d));
	}

	template <typename D, typename V>
	static HWY_INLINE V evaluate(D d, V x)
	{
		return hn::Log1p(d, x);
	}

	template <typename T>
	static HWY_INLINE T evaluate_element(T x)
	{
		return std::log1p(x);
	}
};

struct sin_function
{
	template <typename D, typename V>
	static HWY_INLINE hn::MFromD<D> admits(D d, V x)
	{
		return is_normal_up_to(d, x, set_by_type(d, 39000.0F, 39000.0));
	}

	template <typename D, typename V>
	static HWY_INLINE V evaluate(D d, V x)
	{
		return hn::Sin(d, x);
	}

	template <typename T>
	static HWY_INLINE T evaluate_element(T x)
	{
		return std::sin(x);
	}
};

struct cos_function
{
	template <typename D, typename V>
	static HWY_INLINE hn::MFromD<D> admits(D d, V x)
	{
		return is_normal_up_to(d, x, set_by_type(d, 39000.0F, 39000.0));
	}

	template <typename D, typename V>
	static HWY_INLINE V evaluate(D d, V x)
	{
		return hn::Cos(d, x);
	}

	template <typename T>
	static HWY_INLINE T evaluate_element(T x)
	{
		return std::cos(x);
	}
};

struct sinh_function
{
	template <typename D, typename V>
	static HWY_INLINE hn::MFromD<D> admits(D d, V x)
	{
		return is_normal_up_to(d, x, set_by_type(d, 88.7228F, 709.0));
	}

	template <typename D, typename V>
	static HWY_INLINE V evaluate(D d, V x)
	{
		return hn::Sinh(d, x);
	}

	template <typename T>
	static HWY_INLINE T evaluate_element(T x)
	{
		return std::sinh(x);
	}
};

struct tanh_function
{
	template <typename D, typename V>
	static HWY_INLINE hn::MFromD<D> admits(D d, V x)
	{
		return is_normal_up_to(d, x, set_largest(d));
	}

	template <typename D, typename V>
	static HWY_INLINE V evaluate(D d, V x)
	{
		return hn::Tanh(d, x);
	}

	template <typename T>
	static HWY_INLINE T evaluate_element(T x)
	{
		return std::tanh(x);
	}
};

struct asin_function
{
	template <typename D, typename V>
	static HWY_INLINE hn::MFromD<D> admits(D d, V x)
	{
		return is_normal_up_to(d, x, set_by_type(d, 1.0F, 1.0));
	}

	template <typename D, typename V>
	static HWY_INLINE V evaluate(D d, V x)
	{
		return hn::Asin(d, x);
	}

	template <typename T>
	static HWY_INLINE T evaluate_element(T x)
	{
		return std::asin(x);
	}
};

struct acos_function
{
	template <typename D, typename V>
	static HWY_INLINE hn::MFromD<D> admits(D d, V x)
	{
		return is_normal_up_to(d, x, set_by_type(d, 1.0F, 1.0));
	}

	template <typename D, typename V>
	static HWY_INLINE V evaluate(D d, V x)
	{
		return hn::Acos(d, x);
	}

	template <typename T>
	static HWY_INLINE T evaluate_element(T x)
	{
		return std::acos(x);
	}
};

struct atan_function
{
	template <typename D, typename V>
	static HWY_INLINE hn::MFromD<D> admits(D d, V x)
	{
		return is_normal_up_to(d, x, set_largest(d));
	}

	template <typename D, typename V>
	static HWY_INLINE V evaluate(D d, V x)
	{
		return hn::Atan(d, x);
	}

	template <typename T>
	static HWY_INLINE T evaluate_element(T x)
	{
		return std::atan(x);
	}
};

struct asinh_function
{
	template <typename D, typename V>
	static HWY_INLINE hn::MFromD<D> admits(D d, V x)
	{
		return is_normal_up_to(d, x, set_largest(d));
	}

	template <typename D, typename V>
	static HWY_INLINE V evaluate(D d, V x)
	{
		return hn::Asinh(d, x);
	}

	template <typename T>
	static HWY_INLINE T evaluate_element(T x)
	{
		return std::asinh(x);
	}
};

struct acosh_function
{
	template <typename D, typename V>
	static HWY_INLINE hn::MFromD<D> admits(D d, V x)
	{
		return lies_within(
			d,
			x,
			set_by_type(d, 1.0F, 1.0),
			set_largest(d)
		);
	}

	template <typename D, typename V>
	static HWY_INLINE V evaluate(D d, V x)
	{
		return hn::Acosh(d, x);
	}

	template <typename T>
	static HWY_INLINE T evaluate_element(T x)
	{
		return std::acosh(x);
	}
};

struct atanh_function
{
	template <typename D, typename V>
	static HWY_INLINE hn::MFromD<D> admits(D d, V x)
	{
		return hn::And(
			is_normal_up_to(d, x, set_by_type(d, 1.0F, 1.0)),
			hn::Lt(hn::Abs(x), set_by_type(d, 1.0F, 1.0))
		);
	}

	template <typename D, typename V>
	static HWY_INLINE V evaluate(D d, V x)
	{
		return hn::Atanh(d, x);
	}

	template <typename T>
	static HWY_INLINE T evaluate_element(T x)
	{
		return std::atanh(x);
	}
};

struct atan2_function
{
	template <typename D, typename V>
	static HWY_INLINE hn::MFromD<D> admits(D d, V x, V y)
	{
		return hn::And(
			is_normal_up_to(d, x, set_largest(d)),
			is_normal_up_to(d, y, set_largest(d))
		);
	}

	template <typename D, typename V>
	static HWY_INLINE V evaluate(D d, V x, V y)
	{
		return hn::Atan2(d, x, y);
	}

	template <typename T>
	static HWY_INLINE T evaluate_element(T x, T y)
	{
		return std::atan2(x, y);
	}
};

struct hypot_function
{
	template <typename D, typename V>
	static HWY_INLINE hn::MFromD<D> admits(D d, V x, V y)
	{
		return hn::And(
			is_normal_up_to(d, x, set_largest(d)),
			is_normal_up_to(d, y, set_largest(d))
		);
	}

	template <typename D, typename V>
	static HWY_INLINE V evaluate(D d, V x, V y)
	{
		return hn::Hypot(d, x, y);
	}

	template <typename T>
	static HWY_INLINE T evaluate_element(T x, T y)
	{
		return std::hypot(x, y);
	}
};

/// Load a vector of as many elements as it has lanes.
struct whole_load
{
	template <typename D, typename T>
	HWY_INLINE hn::VFromD<D> operator()(D d, const T *elements) const
	{
		return hn::LoadU(d, elements);
	}
};

/// Load a vector of fewer elements than it has lanes.
struct partial_load
{
	std::size_t count;

	template <typename D, typename T>
	HWY_INLINE hn::VFromD<D> operator()(D d, const T *elements) const
	{
		return hn::LoadN(d, elements, count);
	}
};

/// Evaluate some lanes again, one element at a time.
template <
	typename Function,
	typename D,
	typename V,
	typename M,
	typename... Ts
>
HWY_NOINLINE V replace_lanes(
	D d,
	const V &results,
	const M &replaced,
	std::size_t count,
	const Ts*... arguments
)
{
	using T = hn::TFromD<D>;
	using lanes_type = std::array<T, HWY_MAX_LANES_D(D)>;

	HWY_ALIGN lanes_type result_lanes;
	hn::Store(results, d, result_lanes.data());
	HWY_ALIGN lanes_type replaced_lanes;
	hn::Store(
		hn::IfThenElseZero(replaced, hn::Set(d, T(1))),
		d,
		replaced_lanes.data()
	);

	for (std::size_t i = 0; i < count; ++i)
	{
		if (replaced_lanes[i] != T(0))
		{
			result_lanes[i] = Function::evaluate_element(arguments[i]...);
		}
	}
	return hn::Load(d, result_lanes.data());
}

/// Evaluate a function in the first lanes of a vector, one per element.
template <typename Function, typename D, typename Load, typename... Ts>
HWY_INLINE hn::VFromD<D> evaluate_lanes(
	D d,
	Load load,
	std::size_t count,
	const Ts*... arguments
)
{
	const auto results = Function::evaluate(d, load(d, arguments)...);
	const auto admitted = Function::admits(d, load(d, arguments)...);
	if (HWY_LIKELY(hn::AllTrue(d, admitted)))
	{
		return results;
	}

	const auto replaced = hn::AndNot(admitted, hn::FirstN(d, count));
	if (hn::AllFalse(d, replaced))
	{
		return results;
	}
	return replace_lanes<Function>(d, results, replaced, count, arguments...);
}

/// Evaluate a function over a run.
template <typename Function, typename T, typename... Ts>
HWY_INLINE void evaluate_run(
	std::size_t count,
	T *results,
	const Ts*... arguments
)
{
	const hn::ScalableTag<T> d;
	const auto lanes = hn::Lanes(d);

	std::size_t i = 0;
	for (; i + lanes <= count; i += lanes)
	{
		hn::StoreU(
			evaluate_lanes<Function>(
				d,
				whole_load(),
				lanes,
				(arguments + i)...
			),
			d,
			results + i
		);
	}
	if (i < count)
	{
		const auto rest = count - i;
		hn::StoreN(
			evaluate_lanes<Function>(
				d,
				partial_load{ rest },
				rest,
				(arguments + i)...
			),
			d,
			results + i,
			rest
		);
	}
}

template <typename Function, typename T>
void run_unary(T *results, const T *arguments, std::size_t count)
{
	evaluate_run<Function>(count, results, arguments);
}

template <typename Function, typename T>
void run_binary(
	T *results,
	const T *first,
	const T *second,
	std::size_t count
)
{
	evaluate_run<Function>(count, results, first, second);
}

template <typename T>
void run_sincos(
	T *sines,
	T *cosines,
	const T *arguments,
	std::size_t count
)
{
	const hn::ScalableTag<T> d;
	const auto lanes = hn::Lanes(d);

	std::size_t i = 0;
	for (; i + lanes <= count; i += lanes)
	{
		const whole_load load;
		const auto sine =
			evaluate_lanes<sin_function>(d, load, lanes, arguments + i);
		const auto cosine =
			evaluate_lanes<cos_function>(d, load, lanes, arguments + i);
		hn::StoreU(sine, d, sines + i);
		hn::StoreU(cosine, d, cosines + i);
	}
	if (i < count)
	{
		const auto rest = count - i;
		const partial_load load{ rest };
		const auto sine =
			evaluate_lanes<sin_function>(d, load, rest, arguments + i);
		const auto cosine =
			evaluate_lanes<cos_function>(d, load, rest, arguments + i);
		hn::StoreN(sine, d, sines + i, rest);
		hn::StoreN(cosine, d, cosines + i, rest);
	}
}

template <typename T>
unary_run_function<T> get_unary(unary_elementary_function function)
{
	switch (function)
	{
	case unary_elementary_function::exp:
		return &run_unary<exp_function, T>;
	case unary_elementary_function::exp2:
		return &run_unary<exp2_function, T>;
	case unary_elementary_function::expm1:
		return &run_unary<expm1_function, T>;
	case unary_elementary_function::log:
		return &run_unary<log_function, T>;
	case unary_elementary_function::log2:
		return &run_unary<log2_function, T>;
	case unary_elementary_function::log10:
		return &run_unary<log10_function, T>;
	case unary_elementary_function::log1p:
		return &run_unary<log1p_function, T>;
	case unary_elementary_function::sin:
		return &run_unary<sin_function, T>;
	case unary_elementary_function::cos:
		return &run_unary<cos_function, T>;
	case unary_elementary_function::sinh:
		return &run_unary<sinh_function, T>;
	case unary_elementary_function::tanh:
		return &run_unary<tanh_function, T>;
	case unary_elementary_function::asin:
		return &run_unary<asin_function, T>;
	case unary_elementary_function::acos:
		return &run_unary<acos_function, T>;
	case unary_elementary_function::atan:
		return &run_unary<atan_function, T>;
	case unary_elementary_function::asinh:
		return &run_unary<asinh_function, T>;
	case unary_elementary_function::acosh:
		return &run_unary<acosh_function, T>;
	case unary_elementary_function::atanh:
		return &run_unary<atanh_function, T>;
	}
	return nullptr;
}

template <typename T>
binary_run_function<T> get_binary(binary_elementary_function function)
{
	switch (function)
	{
	case binary_elementary_function::atan2:
		return &run_binary<atan2_function, T>;
	case binary_elementary_function::hypot:
		return &run_binary<hypot_function, T>;
	}
	return nullptr;
}

// The functions Highway chooses a target for, which are no templates.

unary_run_function<float> get_unary_float(unary_elementary_function function)
{
	return get_unary<float>(function);
}

unary_run_function<double> get_unary_double(unary_elementary_function function)
{
	return get_unary<double>(function);
}

binary_run_function<float> get_binary_float(
	binary_elementary_function function
)
{
	return get_binary<float>(function);
}

binary_run_function<double> get_binary_double(
	binary_elementary_function function
)
{
	return get_binary<double>(function);
}

sincos_run_function<float> get_sincos_float()
{
	return &run_sincos<float>;
}

sincos_run_function<double> get_sincos_double()
{
	return &run_sincos<double>;
}

} // anonymous namespace

} // namespace HWY_NAMESPACE
} // namespace cpu
} // namespace rexlib
HWY_AFTER_NAMESPACE();

#if HWY_ONCE

namespace rexlib
{
namespace cpu
{

namespace
{

HWY_EXPORT(get_unary_float);
HWY_EXPORT(get_unary_double);
HWY_EXPORT(get_binary_float);
HWY_EXPORT(get_binary_double);
HWY_EXPORT(get_sincos_float);
HWY_EXPORT(get_sincos_double);

} // anonymous namespace

template <>
unary_run_function<float>
resolve_run_function<float>(unary_elementary_function function)
{
	return HWY_DYNAMIC_DISPATCH(get_unary_float)(function);
}

template <>
unary_run_function<double>
resolve_run_function<double>(unary_elementary_function function)
{
	return HWY_DYNAMIC_DISPATCH(get_unary_double)(function);
}

template <>
binary_run_function<float>
resolve_run_function<float>(binary_elementary_function function)
{
	return HWY_DYNAMIC_DISPATCH(get_binary_float)(function);
}

template <>
binary_run_function<double>
resolve_run_function<double>(binary_elementary_function function)
{
	return HWY_DYNAMIC_DISPATCH(get_binary_double)(function);
}

template <>
sincos_run_function<float>
resolve_run_function<float>(sincos_elementary_function /*function*/)
{
	return HWY_DYNAMIC_DISPATCH(get_sincos_float)();
}

template <>
sincos_run_function<double>
resolve_run_function<double>(sincos_elementary_function /*function*/)
{
	return HWY_DYNAMIC_DISPATCH(get_sincos_double)();
}

} // namespace cpu
} // namespace rexlib

#endif // HWY_ONCE
