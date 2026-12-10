# Code style

The naming, formatting and file rules every source file follows.

`.clang-tidy` is the authority on naming and is enforced in CI (see
[clang-tidy](#clang-tidy)). In short:
`lower_case` for everything but template parameters, which are `CamelCase`;
private members carry `m_`; macros are `UPPER_CASE` with a `REXLIB_` prefix.

Indentation is tabs, four columns wide, and lines stay within 80 columns;
`.editorconfig` states both, with the rules for the other kinds of file. CI
checks every file git tracks against it with editorconfig-checker, which
counts a tab as one character: it holds lines to 80 characters, and the 80
columns are for the editor's ruler and review to hold. An `#include` line is
the one exception, since a path cannot be wrapped: one longer than 80
characters ends in `// editorconfig-checker-disable-line`.

Every source file, the CMake files included, starts with
`SPDX-License-Identifier: GPL-3.0-only`.

Declarations go in a `.hpp`, definitions that must be visible go in an `.inl`
the header includes at its end, and everything else goes in a `.cpp`. A class
defines its members out of line, all of them in its `.inl` or all of them in
its `.cpp`, never some in each: when one definition must be visible, the
whole class is `.hpp` and `.inl`. `inline` is written on the definitions of
an `.inl`, never on a declaration, and a header includes its `.inl`, or a
sibling header that is not public, with quotes.

A header holds one class or one interface and carries its name. An interface
and its implementations, or several small classes, are never grouped in one
header; a helper that is an entity of its own gets its own files.

## Classes

A type that holds data is a `class` with private `m_` members, a constructor
that takes the values and `get_*` accessors. `struct` is for what has no
state, such as functors, tags and traits, and for a mirror of a layout an
operating system defines.

A parameter of class type is a const reference, and so is what a getter
returns of a stored member. A constructor or setter that stores a sequence
takes a `std::vector` by value and moves it in; a `span` is for a sequence
the function only reads, and a getter of a stored sequence returns one.

There are no C arrays. A fixed sequence is a `std::array`, passed as
`make_span(values)` or `values.data()`. A string literal and a buffer handed
to a C interface of the operating system are the exceptions.

An owning pointer is made with `std::make_unique` or `std::make_shared`,
never with `new`. An object every use shares is a function-local static,
destroyed at exit, never one leaked with `new`.

`constexpr` is written through `rexlib/core/platform/constexpr.hpp`:
`REXLIB_CONSTEXPR` on a declaration and `REXLIB_INLINE_CONSTEXPR` on its
definition in an `.inl`.

A header under `src/` includes the headers of a dependency it needs and
holds the dependency's objects by value. Forward declarations, an
implementation behind a pointer and a wrapper that only hides a dependency
are for the public headers, where no dependency may appear.

## Templates

Code that depends on a type is an overload set, a tag dispatch on
`std::true_type` and `std::false_type` with short names, or `std::enable_if`
over the standard traits. There is no `if constexpr` and no trait struct made
for one use. A trait of the project has no `_t` or `_v` alias: its use spells
`typename trait<T>::type`. An overload that rejects its arguments names a
concrete return type, never a `decltype` of the call it rejects. A count
known when compiling travels in a `std::array<T, N>` or a span of fixed
extent, so that it is deduced.

## Errors

A class of the public headers checks what its callers pass and throws
`std::invalid_argument` or `std::out_of_range`, documented with `@throws`,
from a method that is not `noexcept`. `REXLIB_ASSERT` is for code under
`src/`. The one exception is what the library guarantees itself: a program
builder is only handed operands the operation's signature admits, so
`rule_program_builder` states what it relies on from them with `@pre` and
`REXLIB_ASSERT` (see [plugins](plugins.md#the-backend-surface)).

`std::runtime_error`, `std::logic_error` and `std::exception` are never
thrown as such. A failure has a type of its own that derives from
`std::runtime_error`, as `unsupported_operation_error` and `file_error` do.

## Comments

In C++, Python and CMake alike, say **what**, never **why**. The why belongs in the commit message and the pull
request. And only say the what when the code does not already: if a reader
understands the line without the comment, the comment does not go in.

There is not a single `TODO` in the repository. Unfinished work is an issue,
not a comment.

A documentation comment states the contract: what the class or function
does, its parameters, what it guarantees and how it fails. It names no
caller, no particular implementation and no class that does not exist yet.
Every declaration has a comment of its own, each overload included.

Its brief is one plain sentence that starts with a verb or a concrete noun,
such as "Get the number of slots." The body says only what the brief and the
parameters do not, in short sentences with the subject first, and keeps the
preconditions, what a value means at its edges and the thread safety. An
axis is named by its position, "the first axis", never by how fast it varies,
which the strides decide.

A class that implements an interface documents itself and its constructor,
not the methods it overrides: the comment of the interface is their
contract. What is particular to the implementation goes in the comment of
its class.

## Compiler pitfalls

What one of CI's compilers rejects and the others accept.

| Write | Because |
|---|---|
| `const widget value{};` for an object of a class with data members | MSVC C4269 |
| An explicit cast where a value narrows, such as a `float` into `T` | MSVC C4244 |
| `this->` before a member a generic lambda calls | clang `-Wunused-lambda-capture` |
| Logic without branches on `unsigned` values, never `\|` and `&` on `bool` | clang `-Wbitwise-instead-of-logical` |
| A name for a span before a reference into one of its elements | gcc 13 `-Wdangling-reference` |
| A definition outside the class for a `static constexpr` member bound to a reference | C++14 |

## clang-tidy

The `lint` preset runs clang-tidy on the library's sources as they compile,
and a finding fails the build; CI runs it with clang-tidy 23.1.3, from PyPI.
The tests are left out by `tests/.clang-tidy`. `.clang-tidy` turns on the
families `bugprone`, `clang-analyzer`, `cppcoreguidelines`, `misc`,
`performance` and `readability`, and turns off the checks below. A finding
the code means to keep is marked where it is, with `NOLINT(<check>)` and
nothing broader.

| Turned off | Because |
|---|---|
| `readability-identifier-length` | Short names such as `i`, `n` and `x` are the idiom |
| `readability-named-parameter` | An unnamed parameter is how an unused one is marked |
| `readability-implicit-bool-conversion`, `readability-math-missing-parentheses`, `readability-trailing-comma`, `readability-use-concise-preprocessor-directives`, `cppcoreguidelines-use-default-member-init`, `cppcoreguidelines-macro-to-enum` | Matters of taste the code does not follow |
| `readability-magic-numbers`, `cppcoreguidelines-avoid-magic-numbers` | Numerical kernels are made of constants |
| `readability-function-cognitive-complexity`, `readability-convert-member-functions-to-static` | Judgements, not rules |
| `bugprone-crtp-constructor-accessibility` | The CRTP bases are layered (`basic_operation` under `trivial_operation` and `parametric_operation`), so the class the check would befriend is not the one that constructs them |
| `bugprone-easily-swappable-parameters` | Functions take several extents or sizes by design |
| `bugprone-signed-bitwise` | The bit helpers work on any integer type |
| `bugprone-throwing-static-initialization` | Program builders register through static objects by design |
| `cppcoreguidelines-macro-usage` | The `REXLIB_` macros (exports, registration, features) are the design |
| `cppcoreguidelines-pro-bounds-*`, `cppcoreguidelines-pro-type-reinterpret-cast` | Kernels and memory code reach raw memory by design |
| `cppcoreguidelines-narrowing-conversions` | The same check as `bugprone-narrowing-conversions` |
| `cppcoreguidelines-owning-memory` | Memory is owned through RAII types, not `gsl::owner` |
| `cppcoreguidelines-explicit-constructor`, `misc-explicit-constructor` | `span`, `flagset` and the array references convert implicitly by design |
| `misc-header-include-cycle` | Every `.hpp` includes its `.inl`, which includes the `.hpp` |
| `misc-include-cleaner` | It would take an include-what-you-use pass of its own |
| `misc-no-recursion` | Recursion is used where it reads best |
| `performance-enum-size` | An enum's underlying type is part of the API |

Two checks are tuned. `readability-simplify-boolean-expr` leaves a negated
range alone, as in `!(lower <= x && x <= upper)`, which also rejects NaN.
`cppcoreguidelines-rvalue-reference-param-not-moved` accepts an rvalue
container whose elements are moved one by one.

The configuration keeps the forms that every clang-tidy reads, the oldest
included: `Checks` as one comma-separated string and `CheckOptions` as a list
of `key`/`value` pairs. `HeaderFilterRegex` is `.*`: with the dependencies
installed, their headers are system headers, which clang-tidy skips.
