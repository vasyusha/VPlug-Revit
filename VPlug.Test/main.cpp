#include "config/json/load_audit_config_json.hpp"
#include <exception>

#include "include/test_audit_parameter_config.hpp"

#include <iostream>
#include <string>
#include <filesystem>

int main(int argc, const char* argv[])
{
	if(argc < 2)
	{
		std::cerr << "input path json config";
		return 1;
	}
	
	try
	{
		const auto cfg = vplug::modules::parameterAudit::config::json::load_audit_config(argv[1]);
		vplug::tests::parameterAudit::outConsoleConfig(cfg);
	}
	catch(const std::exception& error)
	{
		std::cerr << error.what() << '\n';
		return 1;
	}

	return 0;
}