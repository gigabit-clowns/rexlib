// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_session.hpp>

#include <fixtures/conformance_environment.hpp>

#include <rexlib/core/hardware/device_index.hpp>

#include <exception>
#include <iostream>
#include <memory>
#include <string>

int main(int argc, char *argv[])
{
	Catch::Session session;

	std::string device_name = "cpu";
	session.cli(
		session.cli() |
		Catch::Clara::Opt(device_name, "backend[:id]")
			["--device"]
			("the device the benchmarks run on (default: cpu)")
	);

	const auto status = session.applyCommandLine(argc, argv);
	if (status != 0)
	{
		return status;
	}

	rexlib::device_index device;
	if (!rexlib::parse_device_index(device_name, device))
	{
		std::cerr << "Not a device: " << device_name << '\n';
		return 1;
	}

	// The policy is for the dispatcher of the conformance suite, which the
	// benchmarks do not use.
	std::unique_ptr<const rexlib::conformance_environment> environment;
	try
	{
		environment = std::make_unique<const rexlib::conformance_environment>(
			device,
			rexlib::unsupported_policy::skip
		);
	}
	catch (const std::exception &exception)
	{
		std::cerr << "Cannot open " << device << ": " << exception.what()
			<< '\n';
		return 1;
	}

	rexlib::conformance_environment::set_current(environment.get());
	const auto result = session.run();
	rexlib::conformance_environment::set_current(nullptr);
	return result;
}
