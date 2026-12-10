// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_session.hpp>

#include "fixtures/conformance_environment.hpp"

#include <rexlib/core/hardware/device_index.hpp>

#include <exception>
#include <iostream>
#include <memory>

// The CPU cases built on the conformance fixtures run on the CPU, where an
// operation the CPU cannot run fails its case.
int main(int argc, char *argv[])
{
	std::unique_ptr<const rexlib::conformance_environment> environment;
	try
	{
		environment =
			std::make_unique<const rexlib::conformance_environment>(
				rexlib::device_index("cpu", 0),
				rexlib::unsupported_policy::fail
			);
	}
	catch (const std::exception &exception)
	{
		std::cerr << "Cannot open the CPU: " << exception.what() << '\n';
		return 1;
	}

	rexlib::conformance_environment::set_current(environment.get());
	const auto result = Catch::Session().run(argc, argv);
	rexlib::conformance_environment::set_current(nullptr);
	return result;
}
