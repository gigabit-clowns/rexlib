# Operations

How to decide what an operation computes and how much goes into one.

## The interface

The interface of an operation is what it computes, its operands and how
their batch axes combine. It is not biased towards one implementation: no
operand, parameter or rule is there because of how one backend would write
the program.

An operation has to be viable and efficient on every supported platform.
That may shape its interface a little, as long as the shape serves all of
them.

## The values it defines

Integer arithmetic wraps to the element type, on every backend alike (see
[portable code](backend-layout.md#portable-code)). A result is defined for
every integer, a divisor of zero and a shift by any count included, so
that no value ends the process or depends on the backend. Where an operation
leaves the result of some values undefined, as `copy` does for a floating
point value outside the range of an integer type, its documentation names
them.

## Which arguments it takes

What an operation accepts is stated once, in its declaration: the
constructors of its parameters check their values, and its rules check the
shapes, the element types and the axes. `program_service::build` applies
the rules before it asks any builder, so every backend rejects the same
arguments with the same error. A condition that the rules cannot state yet
is added to them, never to a backend.

## How much one operation does

Fuse the steps of a hot path into one operation when that saves work.
`insert_ctf_slices` evaluates the CTF while it inserts, so no CTF image is
stored. When in doubt, fuse more: fusing too much is better than fusing too
little.

A fused operation has a name that says what it does. A combination that
only one caller could want, and that nothing names, is not an operation.

The steps a fused operation is made of are operations too, so that a caller
who needs one of them alone has it. What they share with the fused
operation is up to the implementation.

An operation takes no mode flag and returns no list of outputs shaped by
one caller. Where fusing would need either, it stops.

A fused operation is right on every layout the library defines. One whose
plain form gives a wrong answer on one of them, as a plain sum of squares
does on a half spectrum, is not proposed.

## Hot paths stay in the library

Every step of a hot path is an operation, the small ones included. A step
done outside the library moves its data off the device and back, and the
time goes into the transfer. When a hot path needs a step the library
lacks, the step is added as an operation.

Work done once, at the start or the end of a run and on the host, is not a
hot path, however many programs repeat it, and is not an operation.
