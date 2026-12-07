# Backlog

Work whose shape is settled and only waits to be scheduled. Everything here
has a known method; nothing here is waiting on a judgement call. Open
questions live in [DECISIONS.md](DECISIONS.md).

Reviewed 1 Oct 2026, against rexlib-python `ea1b87d` and rexlib `09f73158`.

## 1. Finish `Array`'s Python operators

Tracked as issue #115. `python/rexlib/_ndarray.py` installs fifteen of roughly
forty: the five arithmetic binaries, their in-place forms, `__neg__`,
`__abs__`, `__pos__`, `__copy__` and `__deepcopy__`.

Every function the remaining operators reach is bound, so what is left is
installing them in `_ndarray.py`: `__eq__` … `__ge__` from `compare`,
`__pow__` from `power`, the bitwise dunders from `bitwise`, `__floordiv__` and
`__divmod__` from `arithmetic`, `__matmul__` from `linalg`, and
`__getitem__` and `__setitem__` from `subarray`, each with its in-place form
where Python has one.

One trap before the comparisons go in: installing `__eq__` onto `Array`
leaves it hashing by identity, so two equal arrays would be two keys.
`ArrayDescriptor` forwards rexlib's `array_descriptor::hash()` for this
reason. `Array` has no such member in rexlib, so the comparison operators need
an answer about identity before they go in — at the least, `__hash__` set to
`None` beside them.

## 2. Translate the library's exceptions

There is no `nb::exception` anywhere in `python/src/`, so everything rexlib throws
arrives through nanobind's default translation. `unsupported_operation_error`
and `unsupported_capability_error` derive from `std::runtime_error`, which
nanobind does not special-case, so both land as a bare `RuntimeError`.

rexlib tells them apart, and the binding throws that away: an operation no
backend implements and an array the host cannot reach are different mistakes
that a caller cannot tell apart. What already arrives well is what rexlib
throws as a standard exception: `std::invalid_argument` is a `ValueError` and
`std::out_of_range` an `IndexError`.

Register the types once where the module is built so every submodule inherits
them; translate only what genuinely corresponds to a Python builtin and give
the rest types of their own; the tests that assert `RuntimeError` follow.

## 3. Python numbers as operands

An operator or a function of `Array` takes arrays only, so `x * 2` and
`rexlib.less(x, 0.5)` are refused. Both examples make a one-element NumPy
array for every constant (`scalar` in
`examples/python/expectation_maximization/`, the constants of `finish` in
`examples/python/reconstruct/`).

A Python number beside an array takes the type of the array, as the array
API standard says, and is refused where that type cannot hold it: a float
beside an integer array, a complex number beside a real one. Two numbers
are refused. The wrappers of `python/rexlib/` make the one-element array,
with `full` under the context of the call, so the C++ functions keep
taking arrays alone.

## 4. Creation from a shape and a type

`empty`, `zeros`, `ones` and `full` take an `ArrayDescriptor` and a
`MemoryResourceAffinity`. Both examples make their accumulators with
NumPy and `from_dlpack` instead.

The wrappers also take a shape and a type in place of the descriptor,
`rexlib.zeros((n, n), rexlib.NumericalType.float32)`, and make the
contiguous descriptor with `make_contiguous_array_descriptor`. The
affinity becomes a keyword whose default is the device, where an array is
computed with. `arange` and `linspace` get the same default.
