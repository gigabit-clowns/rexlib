# Naming

How implementations and functions are named beyond what `.clang-tidy` checks.

## Implementations of an interface

A class that implements an interface, or narrows one for a backend, is named
`<qualifier>_<interface>`, the qualifier saying which one it is: a backend, a
strategy, a kind of memory. `cpu_device` and `cpu_command_queue` implement
`device` and `command_queue`, `cpu_program` narrows `program` for the CPU
backend, and `host_buffer` and `eager_dispatcher` implement `buffer` and
`dispatcher`. Its files carry the same name.

The name stands on its own, without the namespace around it. A backend keeps
its code in a namespace of its own, `rexlib::cpu` here and `rexlib::cuda` in
`plugins/cuda/`, so that its
helpers cannot clash with those of another backend loaded into the same
process; that namespace is never what tells an implementation from its
interface. So the CPU device is `rexlib::cpu::cpu_device`, and inside the
backend a plain `device` is the interface.

## Functions of a fixed number of axes

A function acting along the last two or three axes is the operation that
acts along named axes, with the axes filled in. An established NumPy name
keeps NumPy's spelling, as `fft2` and `fft3` do; any other function takes a
`_2d` or `_3d` suffix, as `standardize_background_2d` does.

## Functions that may alias their input

A function that returns its input, or a view of it, when it can and a copy
otherwise has a `_copy` twin that always copies and takes the optional
`array *out`: `cast` and `cast_copy`, `transfer` and `transfer_copy`,
`reshape` and `reshape_copy`. The aliasing one takes an `array &`, so a
read-only array can only be copied.

## Reshaping functions

The functions of `functional/reshaping.hpp` rearrange the axes of an array
without changing its values: `transpose`, `permute_axes`, `swap_axes`,
`matrix_transpose`, `move_axis`, `matrix_diagonal`, `squeeze`, `expand_dims`,
`broadcast_to`, `reshape` and `flatten`. They are not operations: those that
are views build a new layout over the storage of their input, as `subarray`
does, and `reshape` and `flatten` fall back to `copy` when the layout of the
input cannot be re-strided. "Layout" names `strided_layout` and "view" the
result of `subarray`, so neither names this family.

## Shared objects

An object without state that every use shares is reached through a static
function of its class: `get()`, which returns `const X &`, or `get_shared()`,
which returns `const std::shared_ptr<const X> &`, when those who receive it
keep it. There is no `get_instance`. The type of the parameter that takes the
object decides which of the two a class offers, never the reverse.

## Type aliases

In the operation layer, `core/operation/` and what uses it, an alias that
names a type of values ends in `_type`: `pivot_list_type`,
`Op::shape_rule_type`. The standard names (`type`, the iterator traits), the
names in `_t` and `_tag`, and an alias that names an entity, such as a rule
of the catalog or a domain tag, do not.

## em

`em` stands for electron microscopy, in namespaces, directories and names.
Nothing else is abbreviated to it: expectation maximization is written out.
