#pragma once

#include "model/parameter.hpp"
#include "../config/audit_config.hpp"

#include <optional>

namespace vplug::modules::parameterAudit::interfaces
{

namespace model = ::vplug::core::model;

/// Источник параметров одного элемента. Реализация определяет способ доступа к модели.
class IParameterReader
{
public:
    virtual ~IParameterReader() = default;

    /// Поиск по владельцу и GUID или имени. std::nullopt означает отсутствие параметра.
    virtual std::optional<model::Parameter> read(
        const config::ParameterCondition& condition) = 0;
};

}