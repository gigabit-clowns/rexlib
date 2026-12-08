# EM conventions

What every operation of `rexlib::em` agrees on. The documentation of an
operation states how it applies them.

## Coordinates

The x axis is the last axis, y the one before it and z the one before that.
The origin of an image or a volume of extent n lies at the index n / 2,
rounded down, along each axis.

A frequency is a signed index. Along an axis of even extent n, the element
n / 2 of a full axis is the frequency -n / 2, and the last element of the
halved axis is the frequency +n / 2.

Moving an image by +s multiplies its spectrum by a phase:
Y(k) = X(k) exp(-2 pi i k . s / n).

## Transforms

A transform is a 3x4 matrix [A | t] from the frame of the volume to the
frame of the image. A is any matrix, not only a rotation, and only its
first two rows are read. Padding is expressed by the shapes: the frequency
k of an image of extent n lands on K = (N / n) transpose(A) k of a volume
of extent N.

## Half spectra

A spectrum is the output of rfft, and what an operation accumulates is the
input of irfft.

Every sum over a half spectrum weighs an element by its multiplicity: 2
where it also stands for the frequency -k, and 1 on k_x = 0 and on k_x =
n / 2 where it is kept.

A function of a half spectrum says `half_spectrum` in its name.

## Accumulators

An operation that accumulates takes its accumulators as its first inputs
and returns each plus its contribution. Passing them as the outputs updates
them in place.

## Weights

A weight is named by what it has one value for: `weight` for a slice,
`radial_weight` for a shell, `spectrum_weight` for a frequency.
