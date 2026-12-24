# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-unitary-tests
	PRIVATE
		test_half_spectrum_correlation_tally.cpp
		test_half_spectrum_cross_power_tally.cpp
		test_half_spectrum_mean_tally.cpp
		test_half_spectrum_power_tally.cpp
		test_half_spectrum_radial_average_kernel.cpp
		test_half_spectrum_radial_average_kernel_factory.cpp
		test_half_spectrum_shell_run.cpp
		test_half_spectrum_value_tally.cpp
		test_radial_half_spectrum_map_kernel.cpp
		test_radial_half_spectrum_map_maker.cpp
		test_radial_half_spectrum_map_maker_factory.cpp
)
