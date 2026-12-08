// SPDX-License-Identifier: GPL-3.0-only

// A0 spike, E2. Mathematics on the device against the host's, as the
// largest difference in units of the last place: real functions on float
// and double, and arithmetic and functions on complex values computed as
// ::cuda::std::complex on the device and std::complex on the host.

#include "../cuda/portable_configuration.hpp"
#include "../portable/functors.hpp"
#include "../cuda/element_model.hpp"
#include "device_run.hpp"

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdint>
#include <limits>
#include <type_traits>

namespace
{

using rexlib::cuda::device_complex;

#define SPIKE_UNARY(name) \
	struct name##_functor \
	{ \
		template <typename T> \
		REXLIB_PORTABLE_FUNCTION auto operator()(T x) const noexcept \
			-> decltype(name(x)) \
		{ \
			using std::name; \
			return name(x); \
		} \
	}

// Declared so that decltype(name(x)) finds them for arithmetic types; a
// complex type finds its own by argument-dependent lookup.
using std::abs; using std::sqrt; using std::sin; using std::cos;
using std::tan; using std::exp; using std::log; using std::log1p;
using std::expm1; using std::exp2; using std::log2; using std::log10;
using std::sinh; using std::cosh; using std::tanh; using std::asin;
using std::acos; using std::atan; using std::asinh; using std::acosh;
using std::atanh; using std::cbrt; using std::floor; using std::ceil;
using std::trunc;

SPIKE_UNARY(abs); SPIKE_UNARY(sqrt); SPIKE_UNARY(sin); SPIKE_UNARY(cos);
SPIKE_UNARY(tan); SPIKE_UNARY(exp); SPIKE_UNARY(log); SPIKE_UNARY(log1p);
SPIKE_UNARY(expm1); SPIKE_UNARY(exp2); SPIKE_UNARY(log2); SPIKE_UNARY(log10);
SPIKE_UNARY(sinh); SPIKE_UNARY(cosh); SPIKE_UNARY(tanh); SPIKE_UNARY(asin);
SPIKE_UNARY(acos); SPIKE_UNARY(atan); SPIKE_UNARY(asinh); SPIKE_UNARY(acosh);
SPIKE_UNARY(atanh); SPIKE_UNARY(cbrt); SPIKE_UNARY(floor); SPIKE_UNARY(ceil);
SPIKE_UNARY(trunc);

#define SPIKE_BINARY(name) \
	struct name##_functor \
	{ \
		template <typename T> \
		REXLIB_PORTABLE_FUNCTION T operator()(T x, T y) const noexcept \
		{ \
			using std::name; \
			return name(x, y); \
		} \
	}

SPIKE_BINARY(pow); SPIKE_BINARY(atan2); SPIKE_BINARY(hypot);
SPIKE_BINARY(fmod); SPIKE_BINARY(copysign); SPIKE_BINARY(fmax);

struct multiply_functor
{
	template <typename T>
	REXLIB_PORTABLE_FUNCTION T operator()(T x, T y) const noexcept
	{
		return x * y;
	}
};

struct divide_functor
{
	template <typename T>
	REXLIB_PORTABLE_FUNCTION T operator()(T x, T y) const noexcept
	{
		return x / y;
	}
};

struct floor_mod_like_functor
{
	// x - floor(x / y) * y: a product and a sum a compiler may contract.
	template <typename T>
	REXLIB_PORTABLE_FUNCTION T operator()(T x, T y) const noexcept
	{
		using std::floor;
		return x - floor(x / y) * y;
	}
};

std::uint64_t next_random(std::uint64_t &state)
{
	state = state * 6364136223846793005ULL + 1442695040888963407ULL;
	return state >> 11;
}

template <typename T>
T uniform(std::uint64_t &state, T low, T high)
{
	const double unit =
		static_cast<double>(next_random(state)) / 9007199254740992.0;
	return static_cast<T>(low + (high - low) * unit);
}

template <typename T>
std::vector<T> make_reals(std::size_t count, T low, T high, std::uint64_t seed)
{
	std::vector<T> result(count);
	for (auto &value : result)
	{
		value = uniform<T>(seed, low, high);
	}
	return result;
}

std::int64_t ordered(float value)
{
	std::int32_t bits;
	std::memcpy(&bits, &value, sizeof(bits));
	return bits < 0 ? -static_cast<std::int64_t>(bits & 0x7FFFFFFF) : bits;
}

std::int64_t ordered(double value)
{
	std::int64_t bits;
	std::memcpy(&bits, &value, sizeof(bits));
	return bits < 0 ? -(bits & 0x7FFFFFFFFFFFFFFFLL) : bits;
}

struct summary
{
	std::uint64_t max_ulp = 0;
	std::size_t different = 0;
	std::size_t nan_mismatch = 0;
	std::size_t count = 0;
	// Largest |device - host| / |host|, in units of the type's epsilon;
	// for a complex value over the moduli, not per component.
	double max_relative = 0.0;
};

template <typename T>
void accumulate(summary &result, T device, T host)
{
	++result.count;
	if (device != device || host != host)
	{
		result.nan_mismatch += (device != device) != (host != host);
		return;
	}
	const std::int64_t distance = ordered(device) - ordered(host);
	const auto ulp = static_cast<std::uint64_t>(
		distance < 0 ? -distance : distance
	);
	result.different += ulp != 0;
	result.max_ulp = std::max(result.max_ulp, ulp);
}

template <typename T>
void accumulate(summary &result, std::complex<T> device, std::complex<T> host)
{
	summary parts;
	accumulate(parts, device.real(), host.real());
	accumulate(parts, device.imag(), host.imag());
	++result.count;
	result.different += parts.different != 0;
	result.nan_mismatch += parts.nan_mismatch != 0;
	result.max_ulp = std::max(result.max_ulp, parts.max_ulp);
	const double modulus = static_cast<double>(std::abs(host));
	const double distance = static_cast<double>(std::abs(device - host));
	if (modulus > 0.0 && distance == distance && modulus == modulus)
	{
		result.max_relative = std::max(
			result.max_relative,
			distance / modulus /
				static_cast<double>(std::numeric_limits<T>::epsilon())
		);
	}
}

void print(const char *name, const char *type, const summary &result)
{
	std::printf(
		"%-14s %-10s max %8llu ulp, %7.3f%% differ, %zu NaN on one side, "
		"%8.2f eps of the modulus\n",
		name, type, static_cast<unsigned long long>(result.max_ulp),
		100.0 * static_cast<double>(result.different) /
			static_cast<double>(result.count),
		result.nan_mismatch, result.max_relative
	);
}

// Host and device types of one element type: the same for a real, a
// std::complex on the host and a ::cuda::std::complex on the device.
template <typename T>
struct device_type { using type = T; };

template <typename T>
struct device_type<std::complex<T>> { using type = device_complex<T>; };

template <typename Functor, typename X>
void run_unary(const char *name, const char *type, const std::vector<X> &x)
{
	using result_type = decltype(Functor()(x[0]));
	using device_x = typename device_type<X>::type;
	using device_r = typename device_type<result_type>::type;
	const spike::device_array<X> input(x);
	const spike::device_array<result_type> output(x.size());
	rexlib::cuda::contiguous_kernel<Functor, device_r, device_x>
		<<<spike::block_count(x.size()), 256>>>(
			x.size(), reinterpret_cast<device_r*>(output.get()),
			reinterpret_cast<const device_x*>(input.get())
		);
	SPIKE_CHECK(cudaGetLastError());
	const auto device = output.download();
	summary result;
	for (std::size_t i = 0; i < x.size(); ++i)
	{
		accumulate(result, device[i], Functor()(x[i]));
	}
	print(name, type, result);
}

template <typename Functor, typename X>
void run_binary(
	const char *name, const char *type,
	const std::vector<X> &x, const std::vector<X> &y
)
{
	using device_x = typename device_type<X>::type;
	const spike::device_array<X> input_x(x);
	const spike::device_array<X> input_y(y);
	const spike::device_array<X> output(x.size());
	rexlib::cuda::contiguous_kernel<Functor, device_x, device_x, device_x>
		<<<spike::block_count(x.size()), 256>>>(
			x.size(), reinterpret_cast<device_x*>(output.get()),
			reinterpret_cast<const device_x*>(input_x.get()),
			reinterpret_cast<const device_x*>(input_y.get())
		);
	SPIKE_CHECK(cudaGetLastError());
	const auto device = output.download();
	summary result;
	for (std::size_t i = 0; i < x.size(); ++i)
	{
		accumulate(result, device[i], Functor()(x[i], y[i]));
	}
	print(name, type, result);
}

template <typename T>
std::vector<std::complex<T>> make_complex(
	std::size_t count, T extent, std::uint64_t seed
)
{
	std::vector<std::complex<T>> result(count);
	for (auto &value : result)
	{
		const T real = uniform<T>(seed, -extent, extent);
		const T imag = uniform<T>(seed, -extent, extent);
		value = std::complex<T>(real, imag);
	}
	return result;
}

template <typename T>
void run_reals(const char *type)
{
	const std::size_t count = 200000;
	const auto wide = make_reals<T>(count, T(-20), T(20), 1);
	const auto positive = make_reals<T>(count, T(1e-3), T(50), 2);
	const auto unit = make_reals<T>(count, T(-1), T(1), 3);
	const auto above_one = make_reals<T>(count, T(1), T(50), 4);
	const auto other = make_reals<T>(count, T(-20), T(20), 5);

	run_unary<abs_functor, T>("abs", type, wide);
	run_unary<floor_functor, T>("floor", type, wide);
	run_unary<ceil_functor, T>("ceil", type, wide);
	run_unary<trunc_functor, T>("trunc", type, wide);
	run_unary<sqrt_functor, T>("sqrt", type, positive);
	run_unary<cbrt_functor, T>("cbrt", type, wide);
	run_unary<sin_functor, T>("sin", type, wide);
	run_unary<cos_functor, T>("cos", type, wide);
	run_unary<tan_functor, T>("tan", type, wide);
	run_unary<exp_functor, T>("exp", type, wide);
	run_unary<exp2_functor, T>("exp2", type, wide);
	run_unary<expm1_functor, T>("expm1", type, wide);
	run_unary<log_functor, T>("log", type, positive);
	run_unary<log2_functor, T>("log2", type, positive);
	run_unary<log10_functor, T>("log10", type, positive);
	run_unary<log1p_functor, T>("log1p", type, positive);
	run_unary<sinh_functor, T>("sinh", type, wide);
	run_unary<cosh_functor, T>("cosh", type, wide);
	run_unary<tanh_functor, T>("tanh", type, wide);
	run_unary<asin_functor, T>("asin", type, unit);
	run_unary<acos_functor, T>("acos", type, unit);
	run_unary<atan_functor, T>("atan", type, wide);
	run_unary<asinh_functor, T>("asinh", type, wide);
	run_unary<acosh_functor, T>("acosh", type, above_one);
	run_unary<atanh_functor, T>("atanh", type, unit);
	run_binary<pow_functor, T>("pow", type, positive, other);
	run_binary<atan2_functor, T>("atan2", type, wide, other);
	run_binary<hypot_functor, T>("hypot", type, wide, other);
	run_binary<fmod_functor, T>("fmod", type, wide, positive);
	run_binary<copysign_functor, T>("copysign", type, wide, other);
	run_binary<fmax_functor, T>("fmax", type, wide, other);
	run_binary<multiply_functor, T>("multiply", type, wide, other);
	run_binary<divide_functor, T>("divide", type, wide, positive);
	run_binary<floor_mod_like_functor, T>(
		"x-floor(x/y)*y", type, wide, positive
	);
	run_binary<rexlib::portable::floor_divide_functor, T>(
		"floor_div", type, wide, positive
	);
	run_unary<rexlib::portable::round_functor, T>("round", type, wide);
	run_unary<rexlib::portable::sign_functor, T>("sign", type, wide);
}

template <typename T>
void run_complex(const char *type)
{
	using C = std::complex<T>;
	const std::size_t count = 200000;
	const auto x = make_complex<T>(count, T(4), 11);
	const auto y = make_complex<T>(count, T(4), 12);

	run_binary<rexlib::portable::add_functor, C>("add", type, x, y);
	run_binary<multiply_functor, C>("multiply", type, x, y);
	run_binary<divide_functor, C>("divide", type, x, y);
	run_binary<rexlib::portable::conjugated_product_functor, C>(
		"conj(x)*y", type, x, y
	);
	run_unary<rexlib::portable::sign_functor, C>("sign", type, x);
	run_unary<abs_functor, C>("abs", type, x);
	run_unary<sqrt_functor, C>("sqrt", type, x);
	run_unary<exp_functor, C>("exp", type, x);
	run_unary<log_functor, C>("log", type, x);
	run_unary<sin_functor, C>("sin", type, x);
	run_unary<cos_functor, C>("cos", type, x);
	run_unary<tan_functor, C>("tan", type, x);
	run_unary<sinh_functor, C>("sinh", type, x);
	run_unary<cosh_functor, C>("cosh", type, x);
	run_unary<tanh_functor, C>("tanh", type, x);
	run_unary<asin_functor, C>("asin", type, x);
	run_unary<acos_functor, C>("acos", type, x);
	run_unary<atan_functor, C>("atan", type, x);
	run_unary<asinh_functor, C>("asinh", type, x);
	run_unary<acosh_functor, C>("acosh", type, x);
	run_unary<atanh_functor, C>("atanh", type, x);
	run_binary<pow_functor, C>("pow", type, x, y);
}

} // namespace

int main()
{
	run_reals<float>("float32");
	run_reals<double>("float64");
	run_complex<float>("complex64");
	run_complex<double>("complex128");
	return 0;
}
