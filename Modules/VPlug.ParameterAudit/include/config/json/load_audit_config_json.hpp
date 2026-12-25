#pragma once

#include "../audit_config.hpp"
#include <nlohmann/json.hpp>

#include <filesystem>

namespace vplug::modules::parameterAudit::config::json
{
	AuditConfig load_audit_config(const std::filesystem::path& path);

	AuditGroup parse_group(const nlohmann::json& group);

}

