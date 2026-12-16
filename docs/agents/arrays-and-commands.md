# Arrays and the commands that access them

How commands on the memory of an array are ordered.

A queue runs a command after the commands it depends on and promises no other
order, so two commands that touch the same memory have to be ordered by a
dependency. Arrays keep the record that makes this automatic: every array
carries an `access_hazard_tracker` holding the tokens of the commands that
still write or read its memory. Whoever launches a program takes the
dependencies of the command from the trackers of its operands, and records
the token it gets back on them. Inside the library that is `launch`, of
`src/core/dispatch/launch.hpp`, and nothing else: the eager dispatcher builds
a program and launches it there, and whatever builds its programs once, as a
pipeline does, launches them there too.

Three rules follow for anything that touches the memory of an array:

- An array over the memory of another is built from that array, through the
  constructor of `array_implementation` that takes one, never from
  `share_storage()`. That is what makes the two share a tracker; `subarray`
  and the complex views do it. Two arrays built separately over one buffer are
  not ordered against each other.
- The host reaches an array through `get_host_data`, which waits for the
  commands in its way. `buffer::get_host_ptr` waits for nothing.
- A caller that needs the commands on an array finished, and no pointer,
  asks `wait`: it blocks for the same commands, serves memory the host cannot
  address and revokes no stamp. It bounds the work a thread enqueues ahead of
  the device, since a backend that runs commands later returns from `submit`
  before they are done.
- Memory an allocator hands out comes with a token. Whoever allocates gives it
  to the tracker of the new array, or to the dependencies of the command when
  the buffer belongs to no array.

## What an array holds

A program may make something of an input before it uses it, such as a copy
in a representation of its own, and want to keep it for as long as the input
holds the same contents. So the memory of an array also carries the stamp of
what it contains, beside its tracker and shared the same way. `launch` binds
the stamp of every input to the command, next to its buffer
(`command::bind_input_stamps`), and the queue hands it to the program. The
program sets it on the descriptor it was built with and asks
`has_contents_of` whether that operand holds what an earlier one held. It
answers yes only for the same memory, layout and data type with no write in
between, and no whenever that is not known. A `content_stamp` has no
comparison of its own, and takes no part in the equality or the hash of a
descriptor: two views of one memory share a stamp and hold different things.
How a program keeps what it made is in
[plugins](plugins.md#keeping-what-a-program-makes-of-an-input).

What an input holds is a fact of one launch, so it travels with the command
and never with the build. The descriptors a builder is given carry no stamp,
and a program serves the same whether it is built for one launch or once for
many.

The answer is right because the library sees every write, which makes five
rules:

- The contents are known only of memory the library allocated for the array:
  the outputs the dispatcher allocates and what `empty` allocates, through
  `array_implementation::make_allocated`. An array built over storage
  somebody supplies, as `from_dlpack` builds one, is never known.
- The stamp of an input is read before the dependencies of the command are
  collected. Read after, it could be the stamp of a write the command does
  not wait for, and a program would keep what it made of older contents
  under it.
- A write renews the stamp. `launch` renews the stamp of every output before
  it submits, so that a command that fails midway has written, and again on
  its way out, whether the command is in the trackers by then or the
  submission threw, so that a stamp another thread read in between stands
  for nothing.
- Handing the memory out to be written revokes the stamp for good, since
  nothing says when the pointer stops being used: `get_host_data` of an
  `array_ref`, and `share_storage()` of a mutable array. To read, ask
  through a const array, which revokes nothing. Inside the library, reach
  the storage of an output through `array_implementation`.
- A program never writes an input buffer, and nothing writes through
  `get_storage()->get_host_ptr()`. Neither can be seen, and either leaves a
  program using what it made of contents that are gone.

An input that is also an output is described as it stands before the
command, which is what the command reads. A command keeps its stamps when it
is copied, and loses them when its inputs are bound again. Writes to one
array dispatched from two threads at once are a race with or without stamps.

Producing a stamp and renewing it stay inside the library: outside it a
command can only say that nothing is known. A dispatcher or a pipeline
written outside the library therefore saves nothing, and the way to open
that is to make `launch` public, not the stamps.

## The array classes

An array is one of four classes with no common base. `array` and
`const_array` own their memory and move but do not copy; `array_ref` and
`const_array_ref` own nothing and are what a function takes. A conversion is
implicit only from owning to not owning and from mutable to read-only. A
second owner of the same memory is asked for by name, with `share()` or
`share_const()`.
