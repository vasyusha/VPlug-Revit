#pragma once

#include "../result/element_result.hpp"
#include "model/element.hpp"
#include "../interfaces/i_parameter_reader.hpp"

namespace vplug::modules::parameterAudit::audit
{

/// Проверяет все правила уже отобранного элемента. Каждое правило учитывается один раз.
result::ElementResult audit_element(
    const ::vplug::core::model::Element& element,
    interfaces::IParameterReader& reader,
    const config::AuditGroup& group);

}
