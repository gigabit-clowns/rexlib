# Examples

What a program under `examples/` follows. Where an example lives and how
one is added is in `examples/README.md`.

## Command line

A program takes UNIX options, each with a short form and a long one,
hyphenated: `-o`, `--output`. Being compatible with RELION means reading
and writing its files, not taking its options. Alternatives that exclude
each other are the flags of one exclusive group, one of them the default.

## Devices

An example that computes with rexlib takes the device as `-d`, `--device`,
`cpu` by default, and runs on any. What the host makes for the device goes
through arrays rexlib allocated with the host affinity, which the device
copies from asynchronously and which the CPU shares, and then `to_device`.
Constants and accumulators are made on the device. The copies go through a
queue of their own. Nothing is read back inside a loop, and the loop bounds
how far the host runs ahead of the device with `rexlib.wait`. What a batch
holds on the device is kept until the batch has been waited for: memory given
back earlier is reused by the next copy, which then waits for the
computation. A timing the program prints says what the host waited for, not
what the device did, which is for a profiler.

The operations that read slices of a volume keep a prepared copy of it, as
large as the volume, in the program cache of their dispatcher. A program that
needs that memory afterwards gives them a dispatcher of its own, and drops
it.

An example whose work is bound by reading and writing runs on the CPU alone,
and says so where it opens the device.

## Images

A stack of images may declare them as volumes of one section, and vitrio then
gives each an axis of extent 1 before its rows. An example checks the shape of
an image and takes that axis out, since an operation would broadcast it.

## Checks

The examples are not run in CI. ruff checks them as it checks every other
Python file.

## Measuring a map

A map is never scored against the reference its particles were aligned to:
the agreement holds the bias as well as the signal. A check randomises the
phases of the reference beyond a shell, and reports the signal and the bias
apart.

A program that measures its own maps compares two halves of the particles,
which share no reference beyond the resolution of the first one, by the
Fourier shell correlation of maps made without a prior.
