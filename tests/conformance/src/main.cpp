// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_session.hpp>

#include "fixtures/conformance_environment.hpp"

#include <rexlib/core/hardware/device_index.hpp>

#include <exception>
#include <iostream>
#include <memory>
#include <string>

int main(int argc, char *argv[])
{
	Catch::Session session;

	std::string device_name = "cpu";
	std::string policy_name = "skip";
	session.cli(
		session.cli() |
		Catch::Clara::Opt(device_name, "backend[:id]")
			["--device"]
			("the device the cases run on (default: cpu)") |
		Catch::Clara::Opt(policy_name, "skip|fail")
			["--unsupported"]
			(
				"what a case does with an operation the device cannot run "
				"(default: skip)"
			)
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

	rexlib::unsupported_policy policy;
	if (policy_name == "skip")
	{
		policy = rexlib::unsupported_policy::skip;
	}
	else if (policy_name == "fail")
	{
		policy = rexlib::unsupported_policy::fail;
	}
	else
	{
		std::cerr << "Not a policy for unsupported operations: "
			<< policy_name << '\n';
		return 1;
	}

	std::unique_ptr<const rexlib::conformance_environment> environment;
	try
	{
		environment =
			std::make_unique<const rexlib::conformance_environment>(
				device,
				policy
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
