# SPDX-License-Identifier: GPL-3.0-only

"""The CPU backend: what configures its device beyond a `DeviceIndex`."""

from __future__ import annotations

from ._binding import hardware
from ._binding.backends.cpu import hardware as _cpu_hardware

def create_cpu_device_session(
	threads: int | None = None
) -> hardware.DeviceSession:
	"""
	Create a session on the CPU over a pool of threads of its own.

	Every call creates a new session, and so new threads, as
	`DeviceService.create_device_session` does: create one and activate it
	with `rexlib.device(session)` as many times as needed. A session
	created here is not the one `rexlib.device("cpu")` activates.

	Args:
		threads: The threads a program runs over, the calling thread
			included. None leaves it to the library: one per hardware
			thread, or as many as `REXLIB_NUM_THREADS` says.

	Returns:
		DeviceSession: The new session.

	Raises:
		ValueError: If `threads` is zero.
	"""
	if threads is None:
		return _cpu_hardware.create_cpu_device_session()
	return _cpu_hardware.create_cpu_device_session(threads)

__all__ = ["create_cpu_device_session"]
